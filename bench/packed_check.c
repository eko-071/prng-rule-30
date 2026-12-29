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

static uint64_t reference_generate(prng30_state *st, int k, int d, int start) {
    uint64_t out = 0;
    int      n   = st->width;

    for (int i = 0; i < 64; i++) {
        prng30_step(st);
        uint8_t bit = 0;
        for (int j = 0; j < k; j++)
            bit ^= st->row[(start + j * d) % n];
        out = (out << 1) | (uint64_t)(bit & 1);
    }

    return out;
}

static int advance_to_warmup(prng30_state *st, int warmup) {
    int n    = st->width;
    int base = n / 2;

    if (warmup < base)
        return -1;
    for (int i = base; i < warmup; i++)
        prng30_step(st);

    if (warmup > base) {
        int live = 0;
        for (int i = 0; i < n; i++)
            if (st->row[i]) {
                live = 1;
                break;
            }
        if (!live) {
            st->row[n / 2] = 1;
            for (int i = 0; i < warmup; i++)
                prng30_step(st);
        }
    }

    return 0;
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

    uint64_t parity_words = words < 1000 ? words : 1000;
    uint64_t parity_checked = 0;

    for (size_t w = 0; w < sizeof(widths) / sizeof(widths[0]); w++) {
        int width = widths[w];
        int mid   = width / 2;
        int dlib  = width / 8;

        const int ds[]      = {8, dlib};
        const int starts[]  = {mid, mid - dlib};
        const int warmups[] = {1024, mid};

        for (size_t c = 0; c < sizeof(ds) / sizeof(ds[0]); c++) {
            for (int k = 1; k <= PRNG30_PACKED_MAX_TAPS; k++) {
                prng30_packed_taps taps;
                if (prng30_packed_taps_init(&taps, width, k, ds[c], starts[c]) != 0) {
                    fprintf(stderr, "failed to build taps for width %d k %d\n", width, k);
                    return 1;
                }

                for (size_t s = 0; s < nseeds; s++) {
                    prng30_state lib;
                    if (prng30_init(&lib, seeds[s], width) != PRNG30_OK ||
                        advance_to_warmup(&lib, warmups[c]) != 0) {
                        fprintf(stderr, "reference init failed: width=%d seed=0x%016llx\n",
                                width, (unsigned long long)seeds[s]);
                        prng30_free(&lib);
                        return 1;
                    }

                    prng30_packed_state packed;
                    if (prng30_packed_init(&packed, seeds[s], width, warmups[c]) != 0) {
                        fprintf(stderr, "packed init failed: width=%d seed=0x%016llx\n",
                                width, (unsigned long long)seeds[s]);
                        prng30_free(&lib);
                        return 1;
                    }

                    for (uint64_t i = 0; i < parity_words; i++) {
                        uint64_t a = reference_generate(&lib, k, ds[c], starts[c]);
                        uint64_t b = prng30_packed_generate(&packed, &taps);
                        if (a != b) {
                            fprintf(stderr,
                                    "parity mismatch: width=%d k=%d d=%d start=%d warmup=%d seed=0x%016llx word=%llu reference=0x%016llx packed=0x%016llx\n",
                                    width, k, ds[c], starts[c], warmups[c],
                                    (unsigned long long)seeds[s], (unsigned long long)i,
                                    (unsigned long long)a, (unsigned long long)b);
                            prng30_free(&lib);
                            return 1;
                        }
                        parity_checked++;
                    }

                    prng30_free(&lib);
                }
            }
        }
    }

    printf("packed check: %llu words matched across %llu seeds at widths 64 and 128\n",
           (unsigned long long)checked, (unsigned long long)nseeds);
    printf("tap parity check: %llu words matched across k=1..8 at sweep and library tap settings\n",
           (unsigned long long)parity_checked);
    return 0;
}
