# bignum_pow_full.json

## Purpose

This schema-version-1 manifest is the extended deterministic performance matrix for exact non-modular exponentiation in a fixed-capacity bignum_t. The C11 `bench_matrix` and `benchmark_stats` tools consume it without Python.

## Source and profile coverage

The committed source is `benchmarks/profiles/bignum_pow_full.json`. It contains twelve stable profile identifiers covering zero/one identities, one-, quarter-, half-, variable-, and near-capacity operands, exponentiation and squaring paths, and both end-to-end and kernel-only measurement boundaries. With `R` repetitions and both ST/MT modes, the expected sample count is `12 × 2 × R`.

## Schema and compatibility

The root fields are required `schema_version` integer `1`, `description` string, and `profiles` array. Profile fields are required strings `id`, `input_kind`, `operation_kind`, `measure_mode`, `size_profile`, and `capacity_profile`. The vocabulary is `zero|nonzero|mixed`, `zero|pow|square` plus documented legacy aliases, `end-to-end|kernel-only`, `one|quarter|half|variable|near-capacity`, and `normal|near-capacity`. A changed profile set is not baseline-compatible.

## How to run

```bash
make bench_matrix CONFIG=release BENCH_MATRIX_PROFILE=benchmarks/profiles/bignum_pow_full.json \
  REPORT_NAME=bignum_pow_full BENCH_MATRIX_REPETITIONS=7 \
  BENCH_MATRIX_ITERATIONS=200000 BENCH_MATRIX_MT_TOTAL_ITERATIONS=320000 MT_THREADS=2
```

The raw matrix and robust summary are written to `benchmarks/reports/`. The summary reports median, mean, standard deviation, and MAD per profile/mode group. A candidate is a regression only when its median exceeds both the configured percentage threshold and the baseline MAD noise floor.

## Failure handling

Malformed JSON, unsupported schema, invalid vocabulary, missing/extra profiles, timeout, operation failure, or absent `Benchmark finished.` marker is a non-zero run and cannot become evidence. Near-capacity records are valid inputs with bounded exponent and do not intentionally measure overflow handling; overflow is covered by the API tests.
