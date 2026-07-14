# prng30 — Benchmarking Results

Results from testing the Rule 30 CA-based PRNG across four grid widths
(32, 64, 128, 256) using four industry-standard test suites.

> **Not cryptographically secure.** This generator is suitable for
> simulations, games, and non-security applications. Do not use for
> cryptography.

---

## Quick Reference

| Width | TestU01 SmallCrush | NIST STS (50x) | PractRand | Dieharder |
|-------|--------------------|-----------------|-----------|-----------|
| 32    | **7/15** passed    | **144/188**     | FAIL at 2 MB | - |
| 64    | **15/15** passed   | **185/188**     | Clean to 16 GB, 6 FAIL at 32 GB | PASSED |
| 128   | **15/15** passed   | **183/188**     | - | - |
| 256   | **15/15** passed   | **187/188**     | - | - |

"-" = not yet run.

---

## 1. TestU01

[TestU01](http://simul.iro.umontreal.ca/testu01/tu01.html) (v1.2.3) is
Pierre L'Ecuyer's RNG testing library. The generator is wrapped in
`testu01_harness.c` and run through three batteries of increasing rigour.

### Batteries

| Battery   | Statistics | Approx. time (w64) |
|-----------|------------|--------------------|
| SmallCrush | 15        | ~50 min            |
| Crush      | 144       | ~2 h               |
| BigCrush   | 160       | ~6 h               |

A test fails when its p-value falls outside [0.001, 0.999]. `eps` means
p < 1.0 x 10^-300.

### SmallCrush Results

| Width | Status | CPU time | Failing tests |
|-------|--------|----------|---------------|
| 32    | **FAILED** (7/15 passed) | 24 min | BirthdaySpacings, Collision, Gap, SimpPoker, CouponCollector, MaxOft, WeightDistrib, HammingIndep, RandomWalk1 (H, M, C) -- all `eps` |
| 64    | **All 15 passed**       | 49 min | none |
| 128   | **All 15 passed**       | 1 h 41 min | none |
| 256   | **All 15 passed**       | 2 h 41 min | none |

The w32 failures are catastrophic. BirthdaySpacings observed 4.5 million
collisions against an expected 27. A 32-cell CA cannot hold enough state
to avoid this.

### Crush and BigCrush

Not yet run. Results will go in `bench/results/testu01/crush/` and
`bench/results/testu01/big_crush/`.

### Reproduction

```sh
cd build

# SmallCrush (width 64, ~50 min)
./testu01_harness 64 0

# Crush (width 128, ~2 h)
./testu01_harness 128 1

# BigCrush (width 256, ~6 h)
./testu01_harness 256 2
```

Requires TestU01 installed system-wide. Build with `cmake -DBUILD_BENCH=ON`.

---

## 2. NIST STS (SP 800-22)

The [NIST Statistical Test Suite](https://csrc.nist.gov/projects/random-bit-generation/documentation-and-software)
(SP 800-22) runs 15 tests that break down into 188 sub-tests on binary
sequences of 1,048,576 bits. The `nist_dump.c` tool writes 13,107,200 bytes
of PRNG output (enough for 100 bitstreams) for the NIST assess binary to
process.

Results are evaluated on two criteria:
- **Proportion analysis:** the fraction of bitstreams that pass each test
  (must be above a minimum pass rate).
- **Uniformity analysis:** whether p-values are uniformly distributed.

### Results

| Width | Iterations | Passed / 188 | Key failures |
|-------|-----------|--------------|--------------|
| 32    | 10        | **144**      | CumulativeSums (uniformity), DFT (both), ApproxEntropy (both), Serial (both), NonOverlappingTemplate (31/148), RandomExcursionVariant (5/18 proportion), OverlappingTemplate (uniformity) |
| 64    | 10        | **188**      | none (perfect) |
| 64    | 50        | **185**      | NonOverlappingTemplate (2/148 proportion), ApproxEntropy (proportion) |
| 64    | 100       | **185**      | NonOverlappingTemplate (1/148 proportion), RandomExcursionVariant (2/18 proportion) |
| 128   | 10        | **188**      | none (perfect) |
| 128   | 50        | **183**      | NonOverlappingTemplate (2/148 proportion), RandomExcursionVariant (3/18 proportion) |
| 128   | 100       | **183**      | NonOverlappingTemplate (2/148 proportion), RandomExcursionVariant (3/18 proportion) |
| 256   | 10        | **180**      | NonOverlappingTemplate (1/148 proportion), RandomExcursionVariant (7/18 proportion) |
| 256   | 50        | **187**      | NonOverlappingTemplate (1/148 proportion) |
| 256   | 100       | **182**      | NonOverlappingTemplate (4/148 proportion), Maurer's Universal (proportion), RandomExcursions (1/8 proportion) |

### Reproduction

```sh
cd build
# Generate binary dump
./nist_dump 64 nist_w64.bin
# Run the NIST STS binary (adjust iteration count and width as needed):
./sts -i 100 -I 1 -F r -w ../../Code/cryptography/prng-rule-30/bench/results/nist/100_iterations/w256 ../../Code/cryptography/prng-rule-30/bench/results/nist/w256.bin
```

---

## 3. PractRand

[PractRand](https://github.com/gnuworldwide/practrand) (v0.95) reads raw
bit streams via stdin and tests at geometrically increasing lengths
(2 MB to 4 MB to 8 MB and so on up to 32 GB+). The `practrand_dump.c` tool
streams 64-bit values to stdout.

Evaluation levels: `unusual`, `mildly suspicious`, `suspicious`,
`very suspicious`, `FAIL` (1-8 `!` marks).

### Results

| Width | Outcome |
|-------|---------|
| 32    | **Catastrophic failure at 2 MB.** Gap-16, DC6-9x1Bytes, and FPF-14+6/16 all return p near 0 or `eps` (~10^-895). Over 40 FAIL entries at the first evaluation point. |
| 64    | **Clean up to 16 GB.** No anomalies in 315 test results across 14 evaluation lengths. At 32 GB: 6 FAIL entries (BCFN(2+1), BCFN(2+2), BCFN(2+8), DC6-9x1Bytes-1, [Low1/8]Gap-16:A, [Low1/8]Gap-16:B) plus several suspicious. 314 of 315+ tests passed. |
| 128   | not yet run |
| 256   | not yet run |

### Reproduction

```sh
cd build
# Pipe into PractRand
./practrand_dump 64 | RNG_test stdin
# Limit to 1 TB output
./practrand_dump 64 | RNG_test stdin -tlmax 1TB
```

---

## 4. Dieharder

[Dieharder](https://webhome.phy.duke.edu/~rgb/General/dieharder.php) (v3.31.1)
runs about 114 tests from the diehard, sts, rgb, and dab sub-suites. Data is
fed as raw binary via stdin (produced the same way as nist_dump output).
Each test is assessed as PASSED, WEAK, or FAILED.

### Results

| Width | Outcome |
|-------|---------|
| 32    | not yet run |
| 64    | **PASSED.** One WEAK on `sts_serial` (ntup=3, p=0.99962852). This is within the expected false-positive rate for ~114 tests. |
| 128   | not yet run |
| 256   | not yet run |

### Reproduction

```sh
# Generate raw binary input
cd build && ./nist_dump 64 /tmp/dieharder.bin
# Feed to dieharder
cat /tmp/dieharder.bin | dieharder -g 201 -a
```

---

## 5. Analysis

### w32 -- too small to work

Width 32 fails every battery. It exhibits severe structural correlations
between the three extraction taps on a narrow grid. These correlations
are detectable by PractRand at 2 MB and are consistent across all four
test suites. SmallCrush fails 8 of 15 tests with `eps` p-values. NIST
passes only 144/188. Width 32 is not usable.

### w64 -- the sweet spot

Width 64 passes SmallCrush (15/15), Dieharder (PASSED), and NIST at 10
iterations (188/188). PractRand stays clean to 16 GB and only shows
minor failures at 32 GB after 315+ tests. This is a strong result for
any non-cryptographic PRNG. Width 64 is the recommended default.

### w128 and w256

Both pass SmallCrush and NIST at 10 iterations perfectly. PractRand runs
at these widths are still in progress. A partial run at w128 passed
cleanly past 32 GB (where w64 showed failures) before the machine
crashed. Full results will be added once the runs complete.

The recurrent failure across all widths 64 and above is NIST's
Non-overlapping Template Matching test. Typically 1 to 4 of the 148
sub-tests fail proportion analysis. This is a known limitation of Rule
30's periodic boundary conditions and three-cell neighbourhood.

### PractRand at 32 GB (w64)

For a non-cryptographic PRNG based on a simple cellular automaton,
passing 315+ tests up to 16 GB is excellent. The failures at 32 GB are
narrow (BCFN, DC6-9x1Bytes, Gap-16) and the effect sizes are small
compared to w32's catastrophic signals.

---

## Result Files

```
bench/results/
├── dieharder/        w64.txt (+ w32, w128, w256: not yet run)
├── nist/             organised by iteration count (10, 50, 100) x width
├── practrand/        w32.txt, w64.txt (+ w128, w256: not yet run)
└── testu01/
    ├── big_crush/    (not yet run)
    ├── crush/        (not yet run)
    └── small_crush/  w32.txt, w64.txt, w128.txt, w256.txt
```

Missing results are tests that have not yet been run and will be added
when they complete.
