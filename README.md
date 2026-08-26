# bignum-pow

[![C/ASM CI](https://github.com/kirill-bayborodov/bignum-pow/actions/workflows/ci.yml/badge.svg)](https://github.com/kirill-bayborodov/bignum-pow/actions/workflows/ci.yml)
[![GitHub release](https://img.shields.io/github/v/release/kirill-bayborodov/bignum-pow?label=release)](https://github.com/kirill-bayborodov/bignum-pow/releases/latest)

`bignum-pow` is a standalone C11 and x86-64 YASM module for exact non-modular exponentiation of a fixed-capacity `bignum_t`. It computes `base^exponent` with a non-negative `uint64_t` exponent, detects results that cannot be represented in `BIGNUM_CAPACITY` words, and commits the public result only after the complete operation succeeds.

The C11 implementation is the readable reference used for correctness tests and baseline measurements. The production YASM implementation is independent of the C11 implementation and does not call C helpers. It follows the System V AMD64 ABI, uses exponentiation by squaring with private stack records, preserves callee-saved registers, and leaves the destination unchanged on every error path.

## Scope and representation

The module uses the `bignum_t` representation supplied by `libs/bignum-core`. The record contains `BIGNUM_CAPACITY` little-endian 64-bit words followed by a `len` field. A canonical value has `0 <= len <= BIGNUM_CAPACITY`, zero words above `len`, and either `len == 0` for zero or a non-zero most-significant word.

The operation is exact rather than modular. Overflow is reported instead of silently truncating high words. The API is thread-safe when independent callers use independent input and output records; the module has no mutable global state.

## Distribution and dependencies

The required core component is a Git submodule at `libs/bignum-core`. The benchmark framework is supplied as the pinned C11 distribution under `libs/benchmark-framework/dist`; CI downloads the latest approved `dist` artifact into that location. The release workflow and protected build files are intentionally unchanged by operation implementation work.

| Component | Location | Purpose |
|---|---|---|
| `bignum-core` | `libs/bignum-core` | Defines `bignum_t` and `BIGNUM_CAPACITY`. |
| `benchmark-framework` | `libs/benchmark-framework/dist` | Provides `benchmark_framework.h`, static library, JSON matrix tools, and profile documentation. |
| GCC | host toolchain | C11 compilation and linking. |
| YASM | host toolchain | x86-64 assembly compilation. |
| pthread | system library | Multithreaded tests and benchmark runner. |
| cppcheck | optional QG tool | Static analysis. |
| Valgrind | optional QG tool | Helgrind/race-detection target. |

Clone with submodules:

```bash
git clone --recurse-submodules https://github.com/kirill-bayborodov/bignum-pow.git
cd bignum-pow
git submodule update --init --recursive
```

## Public API

The contract is declared in [`include/bignum_pow.h`](include/bignum_pow.h):

```c
bignum_pow_status_t bignum_pow(
    const bignum_t *base,
    uint64_t exponent,
    bignum_t *result);
```

| Condition | Status | Destination |
|---|---|---|
| `base == NULL` or `result == NULL` | `BIGNUM_POW_ERROR_NULL_ARG` | Unchanged. |
| `base->len > BIGNUM_CAPACITY` | `BIGNUM_POW_ERROR_LENGTH` | Unchanged. |
| Exact result exceeds capacity | `BIGNUM_POW_ERROR_OVERFLOW` | Unchanged. |
| `exponent == 0` | `BIGNUM_POW_SUCCESS` | Canonical one. |
| Zero base and positive exponent | `BIGNUM_POW_SUCCESS` | Canonical zero. |
| Representable exact result | `BIGNUM_POW_SUCCESS` | Canonical `base^exponent`. |

The function does not modify `base`. On success, all words above the normalized result length are zero. On failure, the output record is byte-for-byte unchanged.

Example:

```c
#include <stdint.h>
#include "bignum_pow.h"

bignum_t base = {0};
bignum_t result = {0};
base.len = 1U;
base.words[0] = UINT64_C(2);

bignum_pow_status_t status = bignum_pow(&base, UINT64_C(10), &result);
/* status == BIGNUM_POW_SUCCESS; result == 1024 */
```

## Build and test

Build the release implementation and dependencies:

```bash
make build CONFIG=release
```

Use `USE_ASM=no` for the C11 reference and `USE_ASM=yes` for the production YASM path. Run the five deterministic test executables with:

```bash
make test CONFIG=release USE_ASM=no
make clean
make test CONFIG=release USE_ASM=yes
```

The suite covers deterministic identities and boundaries, multi-word randomized powers with an independent oracle, transactional output preservation, multithreaded independence, distribution linkage, and benchmark-adapter validation. The expected release summary is:

```text
=== Summary: 0 / 5 failed ===
```

Run safety gates from clean build trees:

```bash
make clean
make test_sanitize CONFIG=debug SAN=address USE_ASM=no
make clean
make test_sanitize CONFIG=debug SAN=undefined USE_ASM=no
make clean
make test_sanitize CONFIG=debug SAN=address USE_ASM=yes
make clean
make test_sanitize CONFIG=debug SAN=undefined USE_ASM=yes
make lint
```

The assembly path is checked by the same differential test suite; no semantic synchronization of the production implementation with the C11 implementation is required or assumed.

## Benchmarks

The project-local runners are:

```text
bin/bench_bignum_pow
bin/bench_bignum_pow_mt
```

Each successful run emits one machine-readable `benchmark=...` line immediately before `Benchmark finished.`. Workloads are deterministic under the same seed, profile, warmup, data count, and iteration settings. Example paired ST/MT measurements are:

```bash
bin/bench_bignum_pow \
  --iterations 100000 --warmup 1000 --data-count 64 --seed 123456789 \
  --input-kind nonzero --operation-kind pow --measure-mode end-to-end \
  --size-profile half --capacity-profile normal

bin/bench_bignum_pow_mt \
  --threads 2 --total-iterations 20000 --warmup 100 --data-count 64 --seed 123456789 \
  --input-kind nonzero --operation-kind pow --measure-mode end-to-end \
  --size-profile half --capacity-profile normal
```

For a fair C11/YASM comparison, keep compiler configuration, source seed, profile, measurement mode, warmup, data count, total work, and thread count identical. Compare fingerprints and checksums before comparing timing; a timing result with a different fingerprint is invalid evidence.

The generic adapter accepts `input_kind` values `zero`, `nonzero`, and `mixed`; operation values `zero`, `pow`, and `square` plus the documented legacy aliases; measurement values `end-to-end` and `kernel-only`; size values `one`, `quarter`, `half`, `variable`, and `near-capacity`; and capacity values `normal` and `near-capacity`. Near-capacity benchmark profiles use bounded exponents and do not intentionally benchmark overflow handling.

## JSON matrix workflow

The committed manifests are [`benchmarks/profiles/bignum_pow_standard.json`](benchmarks/profiles/bignum_pow_standard.json) and [`benchmarks/profiles/bignum_pow_full.json`](benchmarks/profiles/bignum_pow_full.json). Their companion `.json.md` files document the schema, vocabulary, commands, sample-count expectations, and regression semantics.

The pinned C11 matrix tools run without Python:

```bash
make bench_matrix CONFIG=release USE_ASM=no \
  BENCH_MATRIX_PROFILE=benchmarks/profiles/bignum_pow_standard.json \
  REPORT_NAME=c11_standard BENCH_MATRIX_REPETITIONS=7 \
  BENCH_MATRIX_ITERATIONS=200000 BENCH_MATRIX_MT_TOTAL_ITERATIONS=320000 MT_THREADS=2

make bench_matrix CONFIG=release USE_ASM=yes \
  BENCH_MATRIX_PROFILE=benchmarks/profiles/bignum_pow_full.json \
  REPORT_NAME=yasm_full BENCH_MATRIX_REPETITIONS=7 \
  BENCH_MATRIX_ITERATIONS=200000 BENCH_MATRIX_MT_TOTAL_ITERATIONS=320000 MT_THREADS=2
```

The target writes raw samples and robust summaries under `benchmarks/reports/`. A baseline and candidate are comparable only when the profile identifiers, protocol, source revision, compiler mode, seed, repetitions, and thread settings match. Malformed JSON, unsupported vocabulary, callback failures, missing completion markers, or missing/extra profiles invalidate the run.

## Quality gates and protected files

Documentation follows the repository's approved C11/JSON documentation Quality Gate. Public headers document status, ownership, normalization, error, and thread-safety contracts. Source files document algorithm boundaries and ABI obligations. Tests and benchmark adapters document their fixtures and observable evidence.

`Makefile` and `.github/workflows/` are protected and must not be modified for operation implementation. If a host-specific target depends on unavailable `perf` or a generated framework tool, use the approved dist artifact and direct runner/matrix invocation for evidence; do not weaken or edit the protected build system.

## Installation and distribution

```bash
make install CONFIG=release
make dist CONFIG=release
make clean
```

The generated distribution contains the public header and the release object/static artifacts selected by the existing Makefile.

## Contributing

Changes must preserve the public C/ASM ABI and transactional contract, add or update deterministic and multithreaded tests, and include reproducible C11 baseline and YASM comparison evidence. Before submitting a change, run the release tests, both sanitizer modes for both implementations, static analysis, JSON parsing/matrix smoke, and a protected-file diff check.

## License

This project is licensed under the MIT License. See [`LICENSE`](LICENSE) for details.
