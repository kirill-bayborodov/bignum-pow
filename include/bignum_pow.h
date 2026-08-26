/**
 * @file bignum_pow.h
 * @brief Public API for exact exponentiation of a fixed-capacity bignum_t.
 * @details bignum_pow computes base raised to a non-negative uint64_t exponent
 * without modular reduction. The caller owns both records and allocates their
 * storage. The operation uses no global mutable state and publishes the result
 * only after the complete power fits in BIGNUM_CAPACITY words. On NULL input,
 * malformed base length, or arithmetic overflow, the destination is unchanged.
 * Calls on independent records are thread-safe.
 */
#ifndef BIGNUM_POW_H
#define BIGNUM_POW_H

#include <bignum.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Reports the outcome of exact fixed-capacity exponentiation.
 * @details Every non-success status preserves the caller-owned destination.
 */
typedef enum bignum_pow_status {
    BIGNUM_POW_SUCCESS = 0, /**< Exact power completed; result is canonical and represents base^exponent. */
    BIGNUM_POW_ERROR_NULL_ARG = -1, /**< Base or result was NULL; no storage was accessed and the destination is unchanged. */
    BIGNUM_POW_ERROR_LENGTH = -2, /**< base->len exceeded BIGNUM_CAPACITY; no arithmetic was attempted and the destination is unchanged. */
    BIGNUM_POW_ERROR_OVERFLOW = -3 /**< The exact power required more than BIGNUM_CAPACITY words; the destination is unchanged and a smaller exponent may be retried. */
} bignum_pow_status_t;

/**
 * @brief Computes an exact non-negative integer power into caller storage.
 * @details The implementation uses exponentiation by squaring. It validates the
 * base length, treats words above base->len as logically zero, and keeps every
 * intermediate in a private fixed-capacity candidate. Multiplication detects
 * any non-zero word above the representable capacity before publication.
 * @param base [in] Caller-owned input bignum_t; may not be NULL and remains
 * valid for the complete call. Its length must not exceed BIGNUM_CAPACITY.
 * @param exponent [in] Non-negative exponent in the range 0..UINT64_MAX.
 * @param result [out] Caller-owned writable destination; may not alias base and
 * remains unchanged on every error. No ownership is transferred.
 * @return A named bignum_pow_status_t: SUCCESS, ERROR_NULL_ARG,
 * ERROR_LENGTH, or ERROR_OVERFLOW.
 * @pre base and result point to live bignum_t records and do not overlap.
 * @post On success, result is canonical, zero has len == 0, one has len == 1
 * with words[0] == 1, and result represents base^exponent. On error, result is
 * byte-for-byte unchanged.
 * @warning The function is thread-safe only when concurrently used records do
 * not overlap; callers must synchronize shared records.
 * @complexity O(log exponent * BIGNUM_CAPACITY^2) time and O(BIGNUM_CAPACITY)
 * auxiliary space.
 */
bignum_pow_status_t bignum_pow(const bignum_t *base, uint64_t exponent,
                                bignum_t *result);

#ifdef __cplusplus
}
#endif

#endif /* BIGNUM_POW_H */
