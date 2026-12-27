#include <stdio.h>
#include <stdarg.h>
#include <ppu-asm.h>
#include <ppu_intrinsics.h>
#include <sys/spu.h>
#include <sys/systime.h>
#include <sys/process.h>
#include <lv2/process.h>
#include "verify.h"

extern const unsigned char worker_bin[];
static volatile Result slots[MAX_WIDTH];
static sys_spu_thread_t threads[MAX_WIDTH];
static u64 hz;
static const char path[] = "/dev_hdd0/tmp/spe-autonomous.log";

static void record(const char *fmt, ...)
{
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    puts(line);
    fflush(stdout);
    FILE *f = fopen(path, "a");
    if (f) {
        fprintf(f, "%s\n", line);
        fclose(f);
    }
}

static int check(const char *step, int rc)
{
    record("%s rc=0x%08x", step, (unsigned)rc);
    return rc != 0;
}

static double rate[MAX_WIDTH+1], best_single;

static int wait_for(unsigned width, unsigned status, u64 start, u64 timeout)
{
    for (unsigned i = 0; i < width; ++i) {
        while (slots[i].status != status) {
            if (__gettime() - start > timeout) {
                record("TIMEOUT width=%u worker=%u status=%u wanted=%u", width,
                       i, slots[i].status, status);
                return 1;
            }
        }
    }
    __lwsync();
    return 0;
}

static int measure(unsigned width)
{
    if (wait_for(width, READY, __gettime(), 5 * hz)) return 1;
    record("START width=%u ticks=%u", width, TOTAL_TICKS);
    u64 start = __gettime();
    for (unsigned i = 0; i < width; ++i) {
        int rc = sysSpuThreadWriteMb(threads[i], 1);
        if (rc) return check("start mailbox", rc);
    }
    u64 dispatch = __gettime() - start;
    /* No polling, logging or job dispatch for most of the compute window. */
    sysSleep(25);
    if (wait_for(width, FINISHED, start, TOTAL_TICKS + 25 * hz)) return 1;
    u64 elapsed = __gettime() - start;
    record("WALL width=%u ppu_ticks=%llu dispatch_ticks=%llu", width,
           (unsigned long long)elapsed, (unsigned long long)dispatch);
    unsigned total = 0;
    for (unsigned i = 0; i < width; ++i) {
        const volatile Result *r = &slots[i];
        if (!valid(r, i)) {
            record("INVALID width=%u worker=%u blocks=%u ticks=%u",
                   width, i, r->blocks[SPLITS-1], r->ticks[SPLITS-1]);
            return 1;
        }
        uint32_t b[SPLITS], t[SPLITS];
        for (unsigned s = 0; s < SPLITS; ++s) {
            b[s] = r->blocks[s] - (s ? r->blocks[s-1] : 0);
            t[s] = r->ticks[s] - (s ? r->ticks[s-1] : 0);
            double speed = (double)b[s] * 1e9 / t[s];
            if (width == 1 && speed > best_single) best_single = speed;
        }
        total += r->blocks[SPLITS-1];
        record("VERIFIED width=%u worker=%u blocks=%u dec_ticks=%u "
               "split_blocks=%u,%u,%u,%u,%u,%u split_ticks=%u,%u,%u,%u,%u,%u",
               width, i, r->blocks[SPLITS-1], r->ticks[SPLITS-1],
               b[0],b[1],b[2],b[3],b[4],b[5],t[0],t[1],t[2],t[3],t[4],t[5]);
    }
    rate[width] = total * 1e9 / elapsed;
    record("TOTAL width=%u blocks=%u blocks_per_billion_ticks=%.3f", width,total,rate[width]);
    return 0;
}

static int trial(unsigned width)
{
    sysSpuImage image;
    sys_spu_group_t group;
    sysSpuThreadGroupAttribute ga = {0};
    ga.name = "autonomous";
    ga.nsize = sizeof("autonomous");
    ga.type = SPU_THREAD_GROUP_TYPE_NORMAL;
    for (unsigned i = 0; i < width; ++i) slots[i].status = 0;
    __sync_synchronize();
    record("TRIAL width=%u", width);
    if (check("initialize", sysSpuInitialize(width, 0))) return 1;
    if (check("import",sysSpuImageImport(&image,worker_bin,SPU_IMAGE_PROTECT))) return 1;
    int failed = 1;
    if (check("create",sysSpuThreadGroupCreate(&group,width,100,&ga))) goto close;
    for (unsigned i = 0; i < width; ++i) {
        sysSpuThreadAttribute attr = {0};
        attr.name = "chains";
        attr.nsize = sizeof("chains")-1;
        sysSpuThreadArgument args = {(u64)(uintptr_t)&slots[i],i,0,0};
        int rc = sysSpuThreadInitialize(&threads[i],group,i,&image,&attr,&args);
        if (rc) { check("thread init",rc); goto destroy; }
    }
    if (check("start",sysSpuThreadGroupStart(group))) goto destroy;
    failed = measure(width);
    if (failed) {
        int rc = sysSpuThreadGroupTerminate(group,1);
        if (rc) {
            record("terminate rc=0x%08x", (unsigned)rc);
            for (unsigned i = 0; i < width; ++i)
                if (slots[i].status != FINISHED) return 1;
        }
    }
    u32 cause = 0, status = 0;
    if (check("join",sysSpuThreadGroupJoin(group,&cause,&status))) return 1;
    record("joined cause=%u status=%u",cause,status);
    if (cause != SPU_THREAD_GROUP_JOIN_ALL_THREADS_EXIT || status) failed = 1;
    for (unsigned i = 0; i < width; ++i) {
        s32 value = -1;
        int rc = sysSpuThreadGetExitStatus(threads[i], &value);
        if (rc || value) {
            record("exit worker=%u rc=0x%08x status=%d",i,(unsigned)rc,value);
            failed = 1;
        }
    }
destroy:
    failed |= check("destroy",sysSpuThreadGroupDestroy(group));
close:
    failed |= check("close",sysSpuImageClose(&image));
    return failed;
}

int main(void)
{
    hz = sysGetTimebaseFrequency();
    record("BEGIN autonomous tb=%u steps=%u streams=%u", (unsigned)hz, STEPS, CHAINS*LANES);
    if (!hz) return 1;
    int failed = trial(1) || trial(6) || trial(7);
    if (!failed)
        record("SUMMARY best_single=%.3f six_vs_best=%.4f seven_vs_best=%.4f "
               "gain_pct=%.3f over_6x_best_pct=%.3f",best_single,rate[6]/best_single,
               rate[7]/best_single,100.0*(rate[7]/rate[6]-1),100.0*(rate[7]/(6*best_single)-1));
    failed |= check("restore six",sysSpuInitialize(6,0));
    if (!failed) {
        record("END OK calling ExitSpawn2 for PS3LoadX");
        sysProcessExitSpawn2("/dev_hdd0/game/PSL145310/RELOAD.SELF",
                             NULL,NULL,NULL,0,1001,SYS_PROCESS_SPAWN_STACK_SIZE_1M);
        record("ExitSpawn2 unexpectedly returned");
    } else record("END FAIL");
    return 1;
}
