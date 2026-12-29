# prng30 benchmarking

> **Not cryptographically secure.** Do not use this generator for
> cryptography.

## Tap extraction tools

`packed_dump` is a bench-only word-packed variant for widths 64 and 128.
It takes the width, tap count `k`, spacing `d`, start cell, warmup, seed,
and an optional 64-bit word count:

```sh
./packed_dump 64 3 8 24 32 0x83bc3059aa1a3f03 1000 > out.bin
```

For the sweep, `start` is `width/2` and warmup is 1024. For the library
equality check, use `start = width/2 - width/8`, `k = 3`, `d = width/8`
and warmup `width/2`.

`packed_check` compares the packed variant against the library at
`k = 3` for widths 64 and 128 over the recorded seeds, and checks mask-parity
extraction against a direct cell-XOR reference for `k = 1..8` at both the
sweep and library tap settings:

```sh
./packed_check 10000
```

`state_cycle` finds the state preperiod and cycle for widths 32 through
64, using the library initialisation and warmup:

```sh
./state_cycle 48 0x928d83c4ed8ce451
./state_cycle 64 0x83bc3059aa1a3f03 1000000000
```

The optional step limit prints `status=not_found` when reached.

## Legacy benchmark results

These results were collected with the old three-tap extraction scheme
(`n/2`, `n/2 - n/8`, `n/2 + n/8`) and a `time(NULL)` seed. They are kept
for reference only. The runs are not reproducible because the seeds were
not recorded, and they are not part of the tap extraction study.

The old state is archived at the `legacy-width-study` git tag.

## Summary

| Width | TestU01 SmallCrush | NIST STS (10 / 50 / 100 streams) | PractRand | Dieharder |
|---|---|---|---|---|
| 32 | 6/15 passed | 144 / not run / not run | FAIL at 2 MB | 3 passed, 100 failed, 2 weak (incomplete) |
| 64 | 15/15 passed | 188 / 185 / 185 | clean to 16 GB, 6 FAIL at 32 GB | 113 passed, 1 weak |
| 128 | 15/15 passed | 188 / 183 / 183 | no result file | 111 passed, 3 weak |
| 256 | 15/15 passed | 180 / 187 / 182 | no result file | 109 passed, 5 weak |

## TestU01

SmallCrush results are complete. Width 32 has 9 failing statistics, so
6 of 15 passed. Widths 64, 128 and 256 passed all 15 statistics.

Crush was run only partially. Width 32 failed the statistics evaluated
before the run stopped. The partial files for widths 64, 128 and 256
contain no failures in the evaluated portion. BigCrush was not run.

See `results/testu01/` for the raw output.

## NIST SP 800-22

The old runs used `nist_dump` and the NIST STS binary. Width 32 was run
only with 10 streams. The failures at widths 64 and above were mostly in
Non-overlapping Template Matching and Random Excursions Variant.

See `results/nist/` for the result files.

## PractRand

Only widths 32 and 64 have result files.

- Width 32 fails at the 2 MB evaluation point.
- Width 64 is clean to 16 GB and has 6 FAIL entries at 32 GB, plus
  several lower-severity anomalies.
- Width 128 and 256 were not completed and have no result file.

The earlier note that width 128 passed 32 GB before a crash is
unverified and should not be cited.

## Dieharder

Width 64 appears complete: 113 passed, 1 weak, 0 failed.
Width 128 has 111 passed, 3 weak, 0 failed.
Width 256 has 109 passed, 5 weak, 0 failed.

Width 32 is incomplete. Its result file contains 105 entries: 3 passed,
100 failed and 2 weak. It stops partway through the test list and is not
a full 114-test run.

## Reproduction notes

The current harnesses take width and, for TestU01, battery number:

```sh
cd build

./testu01_harness 64 0
./testu01_harness 128 1

./practrand_dump 64 | RNG_test stdin
./practrand_dump 64 | RNG_test stdin -tlmax 1TB

./nist_dump 64 nist_w64.bin
./sts -i 100 -I 1 -F r -w results_dir nist_w64.bin
```

The old runs used time-based seeds. New reported runs must pass and
record fixed seeds instead.

## Result files

```
bench/results/
  dieharder/        w32.txt, w64.txt, w128.txt, w256.txt
  nist/             organised by iteration count and width
  practrand/        w32.txt, w64.txt
  testu01/
    crush/          partial output for all four widths
    small_crush/    w32.txt, w64.txt, w128.txt, w256.txt
```

Missing or empty results indicate runs that were never completed, not
passing results.
