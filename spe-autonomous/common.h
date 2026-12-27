#ifndef AUTONOMOUS_COMMON_H
#define AUTONOMOUS_COMMON_H
#include <stdint.h>
#include <stddef.h>
enum { MAX_WIDTH = 7, CHAINS = 8, LANES = 4, SPLITS = 6, STEPS = 16384 };
#define SPLIT_TICKS 500000000u
#define TOTAL_TICKS (SPLITS * SPLIT_TICKS)

typedef struct __attribute__((aligned(128))) {
    uint32_t state[CHAINS * LANES];
    uint32_t blocks[SPLITS], ticks[SPLITS];
    uint32_t pad[4];
    uint32_t status, id, spare[2];
} Result;
enum { READY = 1, FINISHED = 2, DATA_BYTES = offsetof(Result, status) };
_Static_assert(DATA_BYTES == 192 && sizeof(Result) == 256, "DMA layout");
_Static_assert(TOTAL_TICKS < UINT32_MAX, "decrementer range");
static inline uint32_t seed(unsigned id, unsigned lane)
{
    return (1u + id * CHAINS * LANES + lane) * 0x9e3779b9u;
}
#endif
