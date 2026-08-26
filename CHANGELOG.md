# Changelog

## [0.1.0] - Initial release

### Added

- Added the documented `bignum_pow` C11 API for exact fixed-capacity exponentiation with `uint64_t` exponents.
- Added transactional NULL, malformed-length, and overflow status handling.
- Added an independent x86-64 YASM exponentiation-by-squaring implementation with bounded schoolbook multiplication and System V AMD64 ABI preservation.
- Added deterministic, extended randomized, multithreaded, distribution, and benchmark-adapter tests.
- Added C11 and YASM benchmark runners, a benchmark-framework adapter, and standard/full JSON matrices.
- Added English README, JSON profile companion documents, implementation review evidence, and release workflow documentation.

### Validation

- C11 and YASM release tests passed with `0 / 5` failures.
- AddressSanitizer and UBSan passed for both implementations with zero reported issues.
- The YASM path outperformed the C11 baseline on the paired profiles documented in `IMPLEMENTATION_REVIEW.md`, with matching fingerprints and checksums.
