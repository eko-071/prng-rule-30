#include "../include/prng30.h"
#include "packed_prng30.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static const uint64_t seeds[] = {
    0x0000000000000000ULL,
    0xffffffffffffffffULL,
    0x83bc3059aa1a3f03ULL,
    0xa8609ba186f1146fULL,
    0x928d83c4ed8ce451ULL,
    0x4ae991c539b208a2ULL,
    0x61d9c52c21c5627fULL,
    0xff61d48a4874caffULL,
    0xdc7900e2b3acd189ULL,
    0xbd490b201bb7ecc9ULL,
    0x938af3d88d2f1c5eULL,
    0x874eff1861249096ULL,
};

static void usage(const char *prog) {
    fprintf(stderr, "usage: %s [words]\n", prog);
}

int main(int argc, char *argv[]) {
    uint64_t words = 10000;
    if (argc > 2) {
        usage(argv[0]);
        return 2;
    }
    if (argc == 2) {
        char *end = NULL;
        unsigned long long value = strtoull(argv[1], &end, 10);
        if (!end || *end != '\0' || value == 0) {
            usage(argv[0]);
            return 2;
        }
        words = (uint64_t)value;
    }

    const int widths[] = {64, 128};
    const size_t nseeds = sizeof(seeds) / sizeof(seeds[0]);
    uint64_t checked = 0;

    for (size_t w = 0; w < sizeof(widths) / sizeof(widths[0]); w++) {
        int width  = widths[w];
        int mid    = width / 2;
        int d      = width / 8;
        int start  = mid - d;
        int warmup = width / 2;

        prng30_packed_taps taps;
        if (prng30_packed_taps_init(&taps, width, 3, d, start) != 0) {
            fprintf(stderr, "failed to build taps for width %d\n", width);
            return 1;
        }

        for (size_t s = 0; s < nseeds; s++) {
            prng30_state lib;
            prng30_err err = prng30_init(&lib, seeds[s], width);
            if (err != PRNG30_OK) {
                fprintf(stderr, "library init failed: width=%d seed=0x%016llx err=%d\n",
                        width, (unsigned long long)seeds[s], (int)err);
                return 1;
            }

            prng30_packed_state packed;
            if (prng30_packed_init(&packed, seeds[s], width, warmup) != 0) {
                fprintf(stderr, "packed init failed: width=%d seed=0x%016llx\n",
                        width, (unsigned long long)seeds[s]);
                prng30_free(&lib);
                return 1;
            }

            for (uint64_t i = 0; i < words; i++) {
                uint64_t a = prng30_generate(&lib, 64);
                uint64_t b = prng30_packed_generate(&packed, &taps);
                if (a != b) {
                    fprintf(stderr,
                            "mismatch: width=%d seed=0x%016llx word=%llu library=0x%016llx packed=0x%016llx\n",
                            width, (unsigned long long)seeds[s], (unsigned long long)i,
                            (unsigned long long)a, (unsigned long long)b);
                    prng30_free(&lib);
                    return 1;
                }
                checked++;
            }

            prng30_free(&lib);
        }
    }

    printf("packed check: %llu words matched across %llu seeds at widths 64 and 128\n",
           (unsigned long long)checked, (unsigned long long)nseeds);
    return 0;
}
