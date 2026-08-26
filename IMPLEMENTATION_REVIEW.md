# bignum-pow Implementation Review

## Scope

This review covers the fixed-capacity exact exponentiation API, the C11 reference, the independent x86-64 YASM production path, the benchmark-framework adapter and JSON profiles, and the release Quality Gates. `Makefile` and `.github/workflows/` are protected and were not modified.

## Architecture

The public function accepts a const base record, a `uint64_t` exponent, and a caller-owned result record. The C11 reference uses exponentiation by squaring and private multiplication candidates. The YASM path independently implements the same mathematical operation with a stack frame containing canonical accumulator, factor, and temporary records. Its bounded schoolbook multiplication rejects non-zero high words before publication. Both paths provide unchanged-on-error output and canonical zero-tail output on success.

The YASM entry point uses the System V AMD64 ABI, preserves `rbp`, `rbx`, and `r12`–`r15`, restores `rsp` on all exits, and performs no calls to C helpers. The only internal call is to the local `mul_fixed` assembly routine.

## Functional evidence

| Gate | Result |
|---|---|
| C11 release tests | Passed, `0 / 5` failed |
| YASM release tests | Passed, `0 / 5` failed |
| C11 AddressSanitizer | Passed, 5 tests, 0 issues |
| C11 UBSan | Passed, 5 tests, 0 issues |
| YASM AddressSanitizer | Passed, 5 tests, 0 issues |
| YASM UBSan | Passed, 5 tests, 0 issues |
| Static analysis | Completed; only informational missing-include notices for vendored/generated framework headers |
| JSON standard matrix | C11: 16 samples; YASM: 16 samples |
| Protected-file diff | No `Makefile` or workflow changes |
| Stale template vocabulary | No committed bignum template/bit-test terms remain in module-owned files |

The randomized suite uses an independent 128-word oracle and exercises multi-word bases, exponents zero through six, exact results, and transactional overflow cases. The multithreaded suite runs eight independent workers and detects shared mutable state or ABI corruption.

## Paired performance evidence

The following direct measurements used the same release compiler mode, seed `123456789`, 64 records, 1000 warmup calls, 100000 single-thread calls, and the same end-to-end workload. Fingerprints and checksums matched between C11 and YASM for every profile.

| Profile | C11 ns/call | YASM ns/call | YASM improvement |
|---|---:|---:|---:|
| `one` | 114.619 | 88.825 | 22.5% |
| `quarter` | 136.862 | 135.622 | 0.9% |
| `half` | 300.837 | 244.222 | 18.8% |
| `near-capacity` | 100.244 | 65.856 | 34.3% |

MT measurements used two threads, 20000 total iterations, 100 warmup calls per worker, and the same seed and profiles. The YASM results were `116.206`, `94.806`, `134.867`, and `63.792 ns/call` respectively, compared with C11 `120.654`, `113.537`, `142.002`, and `106.700 ns/call`. These measurements are direct wall-clock evidence; the container's host-specific perf wrapper is not used as an algorithm correctness gate.

## Benchmark matrix evidence

The C11 standard matrix produced 16 samples and the full matrix produced 24 samples. The YASM standard matrix produced 16 samples. All runs emitted the required machine-readable benchmark line followed by `Benchmark finished.` and were summarized by the pinned C11 `benchmark_stats` tool. Matrix artifacts are generated under `benchmarks/reports/` and are intentionally not treated as source documentation.

## Residual limitations

Static analysis reports informational missing-include messages for the vendored benchmark framework's generated transitive headers when cppcheck is invoked over the entire tree; it reports no error-level findings. The standard Makefile's perf wrapper is host-dependent in the sandbox, so direct runners and the framework JSON matrix were used for reproducible timing evidence without changing the protected build system.
