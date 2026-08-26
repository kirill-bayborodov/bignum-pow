/**
 * @file bignum_pow_benchmark_adapter.c
 * @brief Benchmark-framework adapter for exact fixed-capacity bignum powers.
 * @details Each callback operates on one opaque state containing a canonical base,
 * an exponent, and a result. The state is fully initialized from seed and sequence
 * without shared mutable storage. Profiles deliberately select representable powers
 * so benchmark failures measure framework defects rather than expected overflow.
 */
#include "bignum_pow_benchmark_adapter.h"
#include "bignum_pow.h"
#include <string.h>

typedef struct pow_benchmark_state {
    bignum_t base;
    bignum_t result;
    uint64_t exponent;
} pow_benchmark_state_t;

/** @brief Tests whether a string belongs to a NULL-terminated vocabulary. */
static int allowed(const char *value, const char *const *vocabulary)
{
    if (value == NULL) return 0;
    for (size_t i = 0U; vocabulary[i] != NULL; ++i) {
        if (strcmp(value, vocabulary[i]) == 0) return 1;
    }
    return 0;
}

/** @brief Advances the deterministic adapter generator. */
static uint64_t next_value(uint64_t *state)
{
    *state ^= *state << 7U;
    *state ^= *state >> 9U;
    *state ^= *state << 8U;
    return *state;
}

/** @brief Maps a size profile to a valid logical word count. */
static size_t profile_words(const char *profile)
{
    if (strcmp(profile, "one") == 0 || strcmp(profile, "tiny") == 0) return 1U;
    if (strcmp(profile, "quarter") == 0 || strcmp(profile, "small") == 0) return 8U;
    if (strcmp(profile, "half") == 0 || strcmp(profile, "medium") == 0) return 16U;
    if (strcmp(profile, "near-capacity") == 0 || strcmp(profile, "large") == 0) return BIGNUM_CAPACITY;
    return 4U;
}

/** @brief Initializes one deterministic, representable benchmark state. */
static benchmark_adapter_status_t initialize_state(
    void *opaque, uint64_t sequence_index, const benchmark_workload_t *workload,
    void *adapter_context)
{
    pow_benchmark_state_t *state = opaque;
    uint64_t seed;
    size_t words;
    (void)adapter_context;
    if (state == NULL || workload == NULL ||
        bignum_pow_benchmark_validate_workload(workload) != BIGNUM_POW_BENCHMARK_STATUS_SUCCESS) {
        return BENCHMARK_ADAPTER_STATUS_INPUT_ERROR;
    }
    memset(state, 0, sizeof(*state));
    seed = workload->seed ^ (sequence_index + UINT64_C(0x9E3779B97F4A7C15));
    words = profile_words(workload->size_profile);
    if (strcmp(workload->input_kind, "zero") != 0) {
        state->base.len = words;
        for (size_t i = 0U; i < words; ++i) state->base.words[i] = next_value(&seed) | UINT64_C(1);
    }
    if (strcmp(workload->operation_kind, "zero") == 0 ||
        strcmp(workload->operation_kind, "noop") == 0) {
        state->exponent = 0U;
    } else if (words >= BIGNUM_CAPACITY) {
        state->exponent = 1U;
    } else if (strcmp(workload->operation_kind, "square") == 0) {
        state->exponent = 2U;
    } else {
        state->exponent = 1U + (next_value(&seed) % 2U);
    }
    return BENCHMARK_ADAPTER_STATUS_SUCCESS;
}

/** @brief Executes one bignum_pow operation and maps its named status. */
static benchmark_adapter_status_t operate_state(
    void *opaque, uint64_t iteration, const benchmark_workload_t *workload,
    void *adapter_context)
{
    pow_benchmark_state_t *state = opaque;
    (void)iteration;
    (void)workload;
    (void)adapter_context;
    if (state == NULL || bignum_pow(&state->base, state->exponent, &state->result) != BIGNUM_POW_SUCCESS) {
        return BENCHMARK_ADAPTER_STATUS_OPERATION_ERROR;
    }
    return BENCHMARK_ADAPTER_STATUS_SUCCESS;
}

/** @brief Produces an FNV-style checksum over the exponentiation result. */
static uint64_t checksum_state(const void *opaque, uint64_t iteration, void *adapter_context)
{
    const pow_benchmark_state_t *state = opaque;
    uint64_t hash = UINT64_C(1469598103934665603);
    (void)adapter_context;
    if (state == NULL) return 0U;
    hash ^= state->exponent + iteration;
    hash *= UINT64_C(1099511628211);
    hash ^= state->result.len;
    hash *= UINT64_C(1099511628211);
    for (size_t i = 0U; i < state->result.len; ++i) {
        hash ^= state->result.words[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

bignum_pow_benchmark_status_t bignum_pow_benchmark_validate_workload(
    const benchmark_workload_t *workload)
{
    static const char *const input[] = {"zero", "nonzero", "mixed", NULL};
    static const char *const operation[] = {"pow", "square", "zero", "noop", "default", "mixed", NULL};
    static const char *const measure[] = {"end-to-end", "kernel-only", NULL};
    static const char *const size[] = {"one", "quarter", "half", "variable", "near-capacity", "tiny", "small", "medium", "large", NULL};
    static const char *const capacity[] = {"normal", "near-capacity", NULL};
    if (workload == NULL) return BIGNUM_POW_BENCHMARK_STATUS_NULL_ARGUMENT;
    if (!allowed(workload->input_kind, input) || !allowed(workload->operation_kind, operation) ||
        !allowed(workload->measure_mode, measure) || !allowed(workload->size_profile, size) ||
        !allowed(workload->capacity_profile, capacity)) {
        return BIGNUM_POW_BENCHMARK_STATUS_INVALID_PROFILE;
    }
    return BIGNUM_POW_BENCHMARK_STATUS_SUCCESS;
}

bignum_pow_benchmark_status_t bignum_pow_benchmark_adapter_init(
    benchmark_adapter_t *adapter)
{
    if (adapter == NULL) return BIGNUM_POW_BENCHMARK_STATUS_NULL_ARGUMENT;
    memset(adapter, 0, sizeof(*adapter));
    adapter->benchmark_name = "bignum_pow";
    adapter->state_size = sizeof(pow_benchmark_state_t);
    adapter->success_code = BENCHMARK_ADAPTER_STATUS_SUCCESS;
    adapter->initialize = initialize_state;
    adapter->operation = operate_state;
    adapter->checksum = checksum_state;
    return BIGNUM_POW_BENCHMARK_STATUS_SUCCESS;
}
