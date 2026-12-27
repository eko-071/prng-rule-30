#include "packed_prng30.h"

#include <stddef.h>

static uint64_t splitmix64(uint64_t *state) {
    uint64_t z = (*state += 0x9E3779B97F4A7C15ULL);
    z          = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z          = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static int is_empty(const prng30_packed_state *st) {
    return st->lo == 0 && st->hi == 0;
}

static int is_full(const prng30_packed_state *st) {
    if (st->width == 64)
        return st->lo == UINT64_MAX;
    return st->lo == UINT64_MAX && st->hi == UINT64_MAX;
}

static void set_cell(prng30_packed_state *st, int pos, int value) {
    uint64_t mask = (uint64_t)1 << (pos & 63);
    uint64_t *word = (pos < 64) ? &st->lo : &st->hi;
    if (value)
        *word |= mask;
    else
        *word &= ~mask;
}

static void flip_cell(prng30_packed_state *st, int pos) {
    uint64_t mask = (uint64_t)1 << (pos & 63);
    if (pos < 64)
        st->lo ^= mask;
    else
        st->hi ^= mask;
}

static int get_cell(const prng30_packed_state *st, int pos) {
    if (pos < 64)
        return (int)((st->lo >> pos) & 1U);
    return (int)((st->hi >> (pos - 64)) & 1U);
}

void prng30_packed_step(prng30_packed_state *st) {
    if (st->width == 64) {
        uint64_t x     = st->lo;
        uint64_t left  = (x << 1) | (x >> 63);
        uint64_t right = (x >> 1) | (x << 63);
        st->lo         = left ^ (x | right);
        return;
    }

    uint64_t lo     = st->lo;
    uint64_t hi     = st->hi;
    uint64_t left_lo  = (lo << 1) | (hi >> 63);
    uint64_t left_hi  = (hi << 1) | (lo >> 63);
    uint64_t right_lo = (lo >> 1) | (hi << 63);
    uint64_t right_hi = (hi >> 1) | (lo << 63);
    st->lo = left_lo ^ (lo | right_lo);
    st->hi = left_hi ^ (hi | right_hi);
}

int prng30_packed_init(prng30_packed_state *st, uint64_t seed, int width, int warmup) {
    if (!st || (width != 64 && width != 128) || warmup < 0)
        return -1;

    st->width = width;
    st->lo    = seed;
    st->hi    = 0;

    if (width == 128) {
        uint64_t sm_state = seed;
        for (int i = 0; i < 64; i++) {
            uint64_t bit = splitmix64(&sm_state) & 1U;
            st->hi |= bit << i;
        }
    }

    if (is_empty(st) || is_full(st))
        flip_cell(st, width / 2);

    for (int i = 0; i < warmup; i++)
        prng30_packed_step(st);

    if (is_empty(st)) {
        set_cell(st, width / 2, 1);
        for (int i = 0; i < warmup; i++)
            prng30_packed_step(st);
    }

    return 0;
}

int prng30_packed_taps_init(prng30_packed_taps *taps, int width, int k, int d, int start) {
    if (!taps || (width != 64 && width != 128))
        return -1;
    if (k < 1 || k > PRNG30_PACKED_MAX_TAPS || d < 1)
        return -1;
    if (start < 0 || start >= width)
        return -1;
    if (k * d > width)
        return -1;

    taps->count = k;
    for (int i = 0; i < k; i++) {
        int pos = (start + i * d) % width;
        for (int j = 0; j < i; j++)
            if (taps->pos[j] == pos)
                return -1;
        taps->pos[i] = pos;
    }
    return 0;
}

uint64_t prng30_packed_generate(prng30_packed_state *st, const prng30_packed_taps *taps) {
    uint64_t out = 0;
    for (int i = 0; i < 64; i++) {
        prng30_packed_step(st);
        unsigned bit = 0;
        for (int j = 0; j < taps->count; j++)
            bit ^= (unsigned)get_cell(st, taps->pos[j]);
        out = (out << 1) | (uint64_t)(bit & 1U);
    }
    return out;
}
