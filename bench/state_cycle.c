#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint64_t step(uint64_t x, int width, uint64_t mask) {
    uint64_t left  = ((x << 1) | (x >> (width - 1))) & mask;
    uint64_t right = (x >> 1) | ((x & 1U) << (width - 1));
    return (left ^ (x | right)) & mask;
}

static uint64_t init_state(uint64_t seed, int width, uint64_t mask, int warmup) {
    uint64_t x = seed & mask;
    if (x == 0 || x == mask)
        x ^= (uint64_t)1 << (width / 2);
    for (int i = 0; i < warmup; i++)
        x = step(x, width, mask);
    if (x == 0) {
        x |= (uint64_t)1 << (width / 2);
        for (int i = 0; i < warmup; i++)
            x = step(x, width, mask);
    }
    return x;
}

static void usage(const char *prog) {
    fprintf(stderr, "usage: %s <width 32..64> <seed> [max_steps]\n", prog);
}

int main(int argc, char *argv[]) {
    if (argc < 3 || argc > 4) {
        usage(argv[0]);
        return 2;
    }

    char *end = NULL;
    long parsed_width = strtol(argv[1], &end, 10);
    if (!end || *end != '\0' || parsed_width < 32 || parsed_width > 64) {
        usage(argv[0]);
        return 2;
    }
    int width = (int)parsed_width;

    unsigned long long parsed_seed = strtoull(argv[2], &end, 0);
    if (!end || *end != '\0') {
        usage(argv[0]);
        return 2;
    }
    uint64_t seed = (uint64_t)parsed_seed;

    uint64_t max_steps = 0;
    if (argc == 4) {
        max_steps = strtoull(argv[3], &end, 0);
        if (!end || *end != '\0') {
            usage(argv[0]);
            return 2;
        }
    }

    uint64_t mask = (width == 64) ? UINT64_MAX : (((uint64_t)1 << width) - 1U);
    int warmup = (int)width / 2;
    uint64_t x0 = init_state(seed, width, mask, warmup);

    uint64_t power = 1;
    uint64_t period = 1;
    uint64_t tortoise = x0;
    uint64_t hare = step(x0, width, mask);
    uint64_t steps = 0;

    if (max_steps != 0 && steps >= max_steps) {
        printf("width=%d seed=0x%016" PRIx64 " init=0x%016" PRIx64
               " warmup=%d status=not_found steps=%" PRIu64 "\n",
               width, seed, x0, warmup, steps);
        return 0;
    }

    steps++;
    while (tortoise != hare) {
        if (max_steps != 0 && steps >= max_steps) {
            printf("width=%d seed=0x%016" PRIx64 " init=0x%016" PRIx64
                   " warmup=%d status=not_found steps=%" PRIu64 "\n",
                   width, seed, x0, warmup, steps);
            return 0;
        }
        if (power == period) {
            tortoise = hare;
            power <<= 1;
            period = 0;
        }
        hare = step(hare, width, mask);
        period++;
        steps++;
    }

    tortoise = x0;
    hare = x0;
    for (uint64_t i = 0; i < period; i++)
        hare = step(hare, width, mask);
    uint64_t preperiod = 0;
    while (tortoise != hare) {
        tortoise = step(tortoise, width, mask);
        hare = step(hare, width, mask);
        preperiod++;
    }

    printf("width=%d seed=0x%016" PRIx64 " init=0x%016" PRIx64
           " warmup=%d status=found preperiod_steps=%" PRIu64
           " period_steps=%" PRIu64 " period_bytes=%" PRIu64 "\n",
           width, seed, x0, warmup, preperiod, period, period / 8);
    return 0;
}
