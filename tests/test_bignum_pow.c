/**
 * @file test_bignum_pow.c
 * @brief Deterministic API and transactional-contract tests for bignum_pow.
 * @details The tests use small exact powers and inspect the destination byte-for-byte
 * on NULL, malformed-length, and overflow failures.
 */
#include "bignum_pow.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/** @brief Creates a canonical one-word input value. */
static bignum_t value_u64(uint64_t value)
{
    bignum_t result = {0};
    if (value != 0U) {
        result.len = 1U;
        result.words[0] = value;
    }
    return result;
}

/** @brief Verifies a canonical one-word result. */
static void expect_u64(const bignum_t *value, uint64_t expected)
{
    assert(value->len == (expected == 0U ? 0U : 1U));
    assert(value->len == 0U || value->words[0] == expected);
    for (size_t i = value->len; i < BIGNUM_CAPACITY; ++i) {
        assert(value->words[i] == 0U);
    }
}

/** @brief Checks basic powers, exponent zero, and zero/one identities. */
static void test_basic_powers(void)
{
    bignum_t base = value_u64(3U);
    bignum_t result = value_u64(99U);
    assert(bignum_pow(&base, 0U, &result) == BIGNUM_POW_SUCCESS);
    expect_u64(&result, 1U);
    assert(bignum_pow(&base, 1U, &result) == BIGNUM_POW_SUCCESS);
    expect_u64(&result, 3U);
    assert(bignum_pow(&base, 5U, &result) == BIGNUM_POW_SUCCESS);
    expect_u64(&result, 243U);
    base = value_u64(0U);
    assert(bignum_pow(&base, 0U, &result) == BIGNUM_POW_SUCCESS);
    expect_u64(&result, 1U);
    assert(bignum_pow(&base, 7U, &result) == BIGNUM_POW_SUCCESS);
    expect_u64(&result, 0U);
    base = value_u64(1U);
    assert(bignum_pow(&base, UINT64_MAX, &result) == BIGNUM_POW_SUCCESS);
    expect_u64(&result, 1U);
}

/** @brief Checks null, malformed-length, and overflow errors preserve output. */
static void test_error_transaction(void)
{
    bignum_t base = value_u64(2U);
    bignum_t result;
    bignum_t snapshot;
    memset(&result, 0xA5, sizeof(result));
    snapshot = result;
    assert(bignum_pow(NULL, 2U, &result) == BIGNUM_POW_ERROR_NULL_ARG);
    assert(memcmp(&result, &snapshot, sizeof(result)) == 0);
    assert(bignum_pow(&base, 2U, NULL) == BIGNUM_POW_ERROR_NULL_ARG);
    base.len = BIGNUM_CAPACITY + 1U;
    assert(bignum_pow(&base, 2U, &result) == BIGNUM_POW_ERROR_LENGTH);
    assert(memcmp(&result, &snapshot, sizeof(result)) == 0);
    memset(&base, 0, sizeof(base));
    base.len = BIGNUM_CAPACITY;
    for (size_t i = 0U; i < BIGNUM_CAPACITY; ++i) base.words[i] = UINT64_MAX;
    assert(bignum_pow(&base, 2U, &result) == BIGNUM_POW_ERROR_OVERFLOW);
    assert(memcmp(&result, &snapshot, sizeof(result)) == 0);
}

int main(void)
{
    test_basic_powers();
    test_error_transaction();
    puts("bignum_pow deterministic tests: OK");
    return 0;
}
