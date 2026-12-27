#include "packed_prng30.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static void usage(const char *prog) {
    fprintf(stderr,
            "usage: %s <width> <k> <d> <start> <warmup> <seed> [words]\n"
            "  width : 64 or 128\n"
            "  k     : 1..%d\n"
            "  d     : tap spacing, k*d <= width\n"
            "  start : first tap cell, 0..width-1\n"
            "  seed  : decimal or 0x-prefixed hex\n"
            "  words : 64-bit output words (0 or omitted = unlimited)\n",
            prog, PRNG30_PACKED_MAX_TAPS);
}

static int parse_int(const char *text, int *out) {
    char *end = NULL;
    long  value = strtol(text, &end, 0);
    if (!end || *end != '\0' || value < 0 || value > 2147483647L)
        return -1;
    *out = (int)value;
    return 0;
}

static int parse_u64(const char *text, uint64_t *out) {
    char *end = NULL;
    unsigned long long value = strtoull(text, &end, 0);
    if (!end || *end != '\0')
        return -1;
    *out = (uint64_t)value;
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 7 || argc > 8) {
        usage(argv[0]);
        return 2;
    }

    int      width = 0, k = 0, d = 0, start = 0, warmup = 0;
    uint64_t seed = 0, limit = 0;

    if (parse_int(argv[1], &width) != 0 || parse_int(argv[2], &k) != 0 ||
        parse_int(argv[3], &d) != 0 || parse_int(argv[4], &start) != 0 ||
        parse_int(argv[5], &warmup) != 0 || parse_u64(argv[6], &seed) != 0 ||
        (argc == 8 && parse_u64(argv[7], &limit) != 0)) {
        usage(argv[0]);
        return 2;
    }

    prng30_packed_state st;
    if (prng30_packed_init(&st, seed, width, warmup) != 0) {
        fprintf(stderr, "invalid width or warmup\n");
        return 2;
    }

    prng30_packed_taps taps;
    if (prng30_packed_taps_init(&taps, width, k, d, start) != 0) {
        fprintf(stderr, "invalid tap configuration\n");
        return 2;
    }

    uint64_t buf[256];
    uint64_t written = 0;
    while (limit == 0 || written < limit) {
        size_t count = 256;
        if (limit != 0 && limit - written < count)
            count = (size_t)(limit - written);
        for (size_t i = 0; i < count; i++)
            buf[i] = prng30_packed_generate(&st, &taps);
        if (fwrite(buf, sizeof(uint64_t), count, stdout) != count)
            break;
        written += (uint64_t)count;
    }

    return 0;
}
