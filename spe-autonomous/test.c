#include <assert.h>
#include <stdio.h>
#include "verify.h"

int main(void)
{
    Result r = {.status=FINISHED, .id=6};
    for (unsigned s = 0; s < SPLITS; ++s) {
        r.blocks[s] = s + 1;
        r.ticks[s] = (s + 1) * SPLIT_TICKS;
    }
    for (unsigned i = 0; i < CHAINS * LANES; ++i) {
        uint32_t x = seed(r.id, i);
        for (int j = 0; j < STEPS * SPLITS; ++j) {
            x ^= x << 13;
            x ^= x >> 17;
            x ^= x << 5;
        }
        r.state[i] = x;
    }
    assert(valid(&r, 6) && !valid(&r, 5));
    r.state[31] ^= 1;
    assert(!valid(&r, 6));
    r.state[31] ^= 1;
    r.ticks[5]--;
    assert(!valid(&r, 6));
    r.ticks[5]++;
    r.blocks[3] = r.blocks[2];
    assert(!valid(&r, 6));
    r.blocks[3] = 4;
    advance(r.state, (uint64_t)STEPS * 300000u);
    r.blocks[5] += 300000;
    assert(valid(&r, 6));
    puts("PASS: 32 scalar streams, large counts, bad result, index, deadline and progress");
}
