#include "common.h"

/* Each step is linear over bits. Compose powers of two of the step to
 * independently check all 32 final words after billions of updates. */
static uint32_t apply_words(const uint32_t map[32], uint32_t x)
{
    uint32_t out = 0;
    for (int i = 0; x; ++i, x >>= 1)
        if (x & 1) out ^= map[i];
    return out;
}

static void advance(uint32_t state[CHAINS * LANES], uint64_t steps)
{
    uint32_t map[2][32];
    unsigned p = 0;
    for (int i = 0; i < 32; ++i) {
        uint32_t x = 1u << i;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        map[0][i] = x;
    }
    for (; steps; steps >>= 1, p ^= 1) {
        if (steps & 1)
            for (int i = 0; i < CHAINS * LANES; ++i)
                state[i] = apply_words(map[p], state[i]);
        for (int i = 0; i < 32; ++i)
            map[p ^ 1][i] = apply_words(map[p], map[p][i]);
    }
}

static int valid(const volatile Result *r, unsigned id)
{
    if (r->status != FINISHED || r->id != id) return 0;
    uint32_t last = 0;
    for (unsigned s = 0; s < SPLITS; ++s) {
        if (r->blocks[s] <= last || r->ticks[s] < (s+1)*SPLIT_TICKS ||
            r->ticks[s] >= (s+2)*SPLIT_TICKS) return 0;
        last = r->blocks[s];
    }
    uint32_t expected[CHAINS * LANES];
    for (unsigned i = 0; i < CHAINS * LANES; ++i) expected[i] = seed(id, i);
    advance(expected, (uint64_t)last * STEPS);
    for (int i = 0; i < CHAINS * LANES; ++i)
        if (r->state[i] != expected[i]) return 0;
    return 1;
}
