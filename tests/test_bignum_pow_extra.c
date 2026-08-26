/**
 * @file test_bignum_pow_extra.c
 * @brief Extended deterministic tests for multi-word bignum_pow results.
 * @details A fixed-seed generator creates canonical bases with small exponents;
 * an independent 128-word schoolbook oracle determines exact success or overflow.
 */
#include "bignum_pow.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

__extension__ typedef unsigned __int128 test_uint128_t;

/** @brief Advances the fixed-seed test generator. */
static uint64_t next_value(uint64_t *state)
{
    *state ^= *state << 7U;
    *state ^= *state >> 9U;
    *state ^= *state << 8U;
    return *state;
}

/** @brief Computes a reference power in a private 128-word oracle. */
static int oracle_power(const bignum_t *base, unsigned exponent, bignum_t *out)
{
    uint64_t value[128] = {1U};
    size_t value_len = 1U;
    for (unsigned e = 0U; e < exponent; ++e) {
        uint64_t next[128] = {0U};
        for (size_t i = 0U; i < value_len; ++i) {
            test_uint128_t carry = 0U;
            for (size_t j = 0U; j < base->len; ++j) {
                const size_t k = i + j;
                const test_uint128_t sum = (test_uint128_t)value[i] *
                    base->words[j] + next[k] + carry;
                next[k] = (uint64_t)sum;
                carry = sum >> 64U;
            }
            for (size_t k = i + base->len; carry != 0U; ++k) {
                const test_uint128_t sum = (test_uint128_t)next[k] + carry;
                next[k] = (uint64_t)sum;
                carry = sum >> 64U;
            }
        }
        memcpy(value, next, sizeof(value));
        value_len = 128U;
        while (value_len != 0U && value[value_len - 1U] == 0U) --value_len;
        if (value_len == 0U) value_len = 1U;
    }
    memset(out, 0, sizeof(*out));
    for (size_t i = BIGNUM_CAPACITY; i < value_len; ++i) {
        if (value[i] != 0U) return 0;
    }
    out->len = value_len > BIGNUM_CAPACITY ? BIGNUM_CAPACITY : value_len;
    memcpy(out->words, value, out->len * sizeof(uint64_t));
    while (out->len != 0U && out->words[out->len - 1U] == 0U) --out->len;
    return 1;
}

/** @brief Runs randomized exact-result and transactional-overflow cases. */
static void test_randomized(void)
{
    uint64_t seed = UINT64_C(0x9E3779B97F4A7C15);
    for (unsigned case_id = 0U; case_id < 128U; ++case_id) {
        bignum_t base = {0};
        bignum_t expected = {0};
        bignum_t actual;
        const unsigned words = 1U + (unsigned)(next_value(&seed) % 3U);
        const unsigned exponent = (unsigned)(next_value(&seed) % 7U);
        base.len = words;
        for (unsigned i = 0U; i < words; ++i) base.words[i] = next_value(&seed) | 1U;
        memset(&actual, 0x5A, sizeof(actual));
        if (oracle_power(&base, exponent, &expected) != 0) {
            assert(bignum_pow(&base, exponent, &actual) == BIGNUM_POW_SUCCESS);
            assert(memcmp(&actual, &expected, sizeof(actual)) == 0);
        } else {
            bignum_t snapshot = actual;
            assert(bignum_pow(&base, exponent, &actual) == BIGNUM_POW_ERROR_OVERFLOW);
            assert(memcmp(&actual, &snapshot, sizeof(actual)) == 0);
        }
    }
}

int main(void)
{
    test_randomized();
    puts("bignum_pow extended tests: OK");
    return 0;
}
