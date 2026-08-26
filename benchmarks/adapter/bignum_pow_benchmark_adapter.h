/**
 * @file bignum_pow_benchmark_adapter.h
 * @brief Benchmark-framework adapter contract for exact bignum_pow workloads.
 * @details The adapter maps generic framework metadata to deterministic fixed-size
 * base records and non-negative exponents. It owns no heap memory, stores no
 * mutable global state, and exposes the framework's callback status model.
 */
#ifndef BIGNUM_POW_BENCHMARK_ADAPTER_H
#define BIGNUM_POW_BENCHMARK_ADAPTER_H

#include <benchmark_framework.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Reports adapter validation and initialization outcomes.
 */
typedef enum bignum_pow_benchmark_status {
    BIGNUM_POW_BENCHMARK_STATUS_SUCCESS = 0, /**< Adapter action succeeded; outputs are valid. */
    BIGNUM_POW_BENCHMARK_STATUS_NULL_ARGUMENT = 1, /**< A required pointer was NULL; no output was written. */
    BIGNUM_POW_BENCHMARK_STATUS_INVALID_PROFILE = 2 /**< A workload token is unsupported; state is not benchmark-valid. */
} bignum_pow_benchmark_status_t;

/**
 * @brief Initializes generic framework callbacks for bignum_pow.
 * @param adapter [out] Caller-owned callback binding to initialize.
 * @return A named project adapter status; NULL leaves the binding unchanged.
 * @thread_safety Safe for concurrent calls because no mutable global state is used.
 */
bignum_pow_benchmark_status_t bignum_pow_benchmark_adapter_init(
    benchmark_adapter_t *adapter);

/**
 * @brief Validates the workload vocabulary accepted by the bignum_pow adapter.
 * @param workload [in] Borrowed immutable framework workload descriptor.
 * @return SUCCESS, NULL_ARGUMENT, or INVALID_PROFILE.
 * @thread_safety Safe for concurrent calls.
 */
bignum_pow_benchmark_status_t bignum_pow_benchmark_validate_workload(
    const benchmark_workload_t *workload);

#ifdef __cplusplus
}
#endif

#endif /* BIGNUM_POW_BENCHMARK_ADAPTER_H */
