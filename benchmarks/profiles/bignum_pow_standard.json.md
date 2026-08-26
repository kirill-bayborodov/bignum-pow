# bignum_pow_standard.json

## Purpose

This schema-version-1 manifest is the compact deterministic matrix consumed by the pinned C11 `bench_matrix` tool. It launches the bignum_pow ST and MT binaries and records protocol-compliant samples.

## Location and lifecycle

The committed source is `benchmarks/profiles/bignum_pow_standard.json`; generated matrix and summary JSON belong under `benchmarks/reports/`. Profile identifiers are compatibility keys and must remain stable for baseline comparisons.

## Schema and vocabulary

The root requires integer `schema_version: 1`, string `description`, and array `profiles`. Each profile requires `id`, `input_kind`, `operation_kind`, `measure_mode`, `size_profile`, and `capacity_profile`. Inputs are `zero`, `nonzero`, or `mixed`; operations are `zero`, `pow`, or `square` (legacy `noop`, `default`, and `mixed` are accepted by the adapter); measurement is `end-to-end` or `kernel-only`; sizes are `one`, `quarter`, `half`, `variable`, or `near-capacity`; capacity is `normal` or `near-capacity`.

| Profile | Meaning |
|---|---|
| `zero-one-end-to-end` | Zero base, exponent zero, identity result. |
| `nonzero-one-pow-kernel` | One-word non-zero base and bounded exponent. |
| `nonzero-quarter-square-kernel` | Eight-word base, exponent two. |
| `nonzero-half-pow-kernel` | Sixteen-word base and representable bounded exponent. |
| `nonzero-variable-pow-end-to-end` | Deterministic variable-length inputs. |
| `mixed-variable-pow-end-to-end` | Alternating zero/non-zero source records. |
| `near-capacity-*` | Valid capacity-boundary records with exponent one or zero; no invalid-length path is benchmarked. |

## How to run

```bash
make bench_matrix CONFIG=release BENCH_MATRIX_PROFILE=benchmarks/profiles/bignum_pow_standard.json \
  REPORT_NAME=bignum_pow_standard BENCH_MATRIX_REPETITIONS=1 \
  BENCH_MATRIX_ITERATIONS=1001 BENCH_MATRIX_MT_TOTAL_ITERATIONS=2000 MT_THREADS=2
```

The command writes a raw matrix and summary JSON under `benchmarks/reports/`. Each accepted sample contains one `benchmark=...` line immediately before `Benchmark finished.`.

## Baseline and failures

A baseline requires the same manifest, revision, compiler configuration, seed, repetitions, thread count, and measurement boundary. Missing or extra profile IDs invalidate comparison. Malformed JSON, unsupported schema, unsupported vocabulary, callback failure, timeout, or missing completion marker returns non-zero and is excluded from a baseline.
