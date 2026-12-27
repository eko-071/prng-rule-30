#ifndef PRNG30_PACKED_H
#define PRNG30_PACKED_H

#include <stdint.h>

#define PRNG30_PACKED_MAX_TAPS 8

typedef struct {
    int      width;
    uint64_t lo;
    uint64_t hi;
} prng30_packed_state;

typedef struct {
    int count;
    int pos[PRNG30_PACKED_MAX_TAPS];
} prng30_packed_taps;

int prng30_packed_init(prng30_packed_state *st, uint64_t seed, int width, int warmup);

void prng30_packed_step(prng30_packed_state *st);

int prng30_packed_taps_init(prng30_packed_taps *taps, int width, int k, int d, int start);

uint64_t prng30_packed_generate(prng30_packed_state *st, const prng30_packed_taps *taps);

#endif /* PRNG30_PACKED_H */
