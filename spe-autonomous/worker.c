#include <spu_mfcio.h>
#include <sys/spu_thread.h>
#include "common.h"

extern void run_block(uint32_t *state, uint32_t pairs);
static Result out;

static void publish(uint64_t ea, unsigned status)
{
    out.status = status;
    mfc_put(&out.status, ea + DATA_BYTES, 16, 0, 0, 0);
    mfc_read_tag_status_all();
}

int main(uint64_t ea, uint64_t id)
{
    mfc_write_tag_mask(1);
    out.id = id;
    for (unsigned i = 0; i < CHAINS * LANES; ++i)
        out.state[i] = seed(id, i);
    publish(ea, READY);
    spu_read_in_mbox();

    spu_writech(SPU_WrDec, UINT32_MAX);
    const uint32_t start = spu_readch(SPU_RdDec);
    uint32_t blocks = 0;
    for (unsigned s = 0; s < SPLITS; ++s) {
        uint32_t elapsed;
        do {
            run_block(out.state, STEPS / 2);
            ++blocks;
            elapsed = start - spu_readch(SPU_RdDec);
        } while (elapsed < (s + 1) * SPLIT_TICKS);
        out.ticks[s] = elapsed;
        out.blocks[s] = blocks;
    }

    mfc_put(&out, ea, DATA_BYTES, 0, 0, 0);
    mfc_read_tag_status_all();
    publish(ea, FINISHED);
    spu_thread_exit(0);
    return 0;
}
