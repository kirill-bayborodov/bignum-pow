/**
 * @file bignum_pow.c
 * @brief C11 reference implementation of exact bignum exponentiation.
 * @details The reference validates the input length, copies the base into a
 * private normalized candidate, and applies exponentiation by squaring. Each
 * schoolbook multiplication writes to a private zeroed record and checks every
 * discarded high word; the public destination is assigned only after success.
 * The implementation uses GCC's 128-bit integer solely as a precise reference
 * arithmetic aid; the production YASM path is independent.
 */
#include "bignum_pow.h"
#include <string.h>

/** @brief Removes zero words above the most significant non-zero word. */
static void normalize(bignum_t *value)
{
    while (value->len != 0U && value->words[value->len - 1U] == UINT64_C(0)) {
        --value->len;
    }
    if (value->len < BIGNUM_CAPACITY) {
        memset(&value->words[value->len], 0,
               (BIGNUM_CAPACITY - value->len) * sizeof(value->words[0]));
    }
}

/**
 * @brief Multiplies two canonical records into a private candidate.
 * @details Schoolbook multiplication accumulates each 64-bit product in a
 * 128-bit temporary. Any carry beyond capacity means the exact product is not
 * representable. The destination is untouched on overflow.
 * @param left [in] Canonical multiplicand.
 * @param right [in] Canonical multiplier.
 * @param product [out] Private candidate receiving the product on success.
 * @return BIGNUM_POW_SUCCESS or BIGNUM_POW_ERROR_OVERFLOW.
 */
static bignum_pow_status_t multiply(const bignum_t *left,
                                    const bignum_t *right,
                                    bignum_t *product)
{
    size_t i;
    size_t j;
    memset(product, 0, sizeof(*product));
    for (i = 0U; i < left->len; ++i) {
        __uint128_t carry = 0U;
        for (j = 0U; j < right->len; ++j) {
            const size_t index = i + j;
            const __uint128_t term = (__uint128_t)left->words[i] * right->words[j];
            if (index >= BIGNUM_CAPACITY) {
                if (term != 0U || carry != 0U) {
                    return BIGNUM_POW_ERROR_OVERFLOW;
                }
                continue;
            }
            {
                const __uint128_t sum = term + product->words[index] + carry;
                product->words[index] = (uint64_t)sum;
                carry = sum >> 64U;
            }
        }
        for (j = i + right->len; carry != 0U; ++j) {
            if (j >= BIGNUM_CAPACITY) {
                return BIGNUM_POW_ERROR_OVERFLOW;
            }
            {
                const __uint128_t sum = (__uint128_t)product->words[j] + carry;
                product->words[j] = (uint64_t)sum;
                carry = sum >> 64U;
            }
        }
    }
    product->len = left->len + right->len;
    if (product->len > BIGNUM_CAPACITY) {
        product->len = BIGNUM_CAPACITY;
    }
    normalize(product);
    return BIGNUM_POW_SUCCESS;
}

bignum_pow_status_t bignum_pow(const bignum_t *base, uint64_t exponent,
                                bignum_t *result)
{
    bignum_t factor;
    bignum_t accumulator;
    bignum_t candidate;
    bignum_pow_status_t status;

    if (base == NULL || result == NULL) {
        return BIGNUM_POW_ERROR_NULL_ARG;
    }
    if (base->len > BIGNUM_CAPACITY) {
        return BIGNUM_POW_ERROR_LENGTH;
    }

    factor = *base;
    normalize(&factor);
    memset(&accumulator, 0, sizeof(accumulator));
    accumulator.len = 1U;
    accumulator.words[0] = UINT64_C(1);

    if (exponent == 0U) {
        *result = accumulator;
        return BIGNUM_POW_SUCCESS;
    }
    if (factor.len == 0U) {
        memset(&accumulator, 0, sizeof(accumulator));
        *result = accumulator;
        return BIGNUM_POW_SUCCESS;
    }

    while (exponent != 0U) {
        if ((exponent & UINT64_C(1)) != 0U) {
            status = multiply(&accumulator, &factor, &candidate);
            if (status != BIGNUM_POW_SUCCESS) {
                return status;
            }
            accumulator = candidate;
        }
        exponent >>= 1U;
        if (exponent != 0U) {
            status = multiply(&factor, &factor, &candidate);
            if (status != BIGNUM_POW_SUCCESS) {
                return status;
            }
            factor = candidate;
        }
    }
    *result = accumulator;
    return BIGNUM_POW_SUCCESS;
}
