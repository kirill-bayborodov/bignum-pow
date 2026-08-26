/**
 * @file test_bignum_pow_mt.c
 * @brief Multithreaded independence tests for bignum_pow.
 * @details Eight workers repeatedly compute powers into their own records. The
 * test verifies that the allocation-free API has no mutable global state.
 */
#include "bignum_pow.h"
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define NUM_THREADS 8U
#define NUM_ITERATIONS 2000U

typedef struct pow_thread_case {
    bignum_t base;
    bignum_t result;
    unsigned exponent;
    int failed;
} pow_thread_case_t;

/** @brief Computes a one-word expected power for the worker's bounded input. */
static uint64_t expected_small_power(uint64_t base, unsigned exponent)
{
    uint64_t result = 1U;
    for (unsigned i = 0U; i < exponent; ++i) result *= base;
    return result;
}

/** @brief Repeats independent calls and checks each result. */
static void *worker_thread(void *opaque)
{
    pow_thread_case_t *test_case = opaque;
    const uint64_t expected = expected_small_power(test_case->base.words[0],
                                                   test_case->exponent);
    for (size_t iteration = 0U; iteration < NUM_ITERATIONS; ++iteration) {
        if (bignum_pow(&test_case->base, test_case->exponent,
                       &test_case->result) != BIGNUM_POW_SUCCESS ||
            test_case->result.len != 1U ||
            test_case->result.words[0] != expected) {
            test_case->failed = 1;
            return NULL;
        }
    }
    return NULL;
}

int main(void)
{
    pthread_t threads[NUM_THREADS];
    pow_thread_case_t cases[NUM_THREADS];
    for (size_t i = 0U; i < NUM_THREADS; ++i) {
        memset(&cases[i], 0, sizeof(cases[i]));
        cases[i].base.len = 1U;
        cases[i].base.words[0] = (uint64_t)(2U + i);
        cases[i].exponent = 3U;
        assert(pthread_create(&threads[i], NULL, worker_thread, &cases[i]) == 0);
    }
    for (size_t i = 0U; i < NUM_THREADS; ++i) assert(pthread_join(threads[i], NULL) == 0);
    for (size_t i = 0U; i < NUM_THREADS; ++i) assert(cases[i].failed == 0);
    puts("bignum_pow multithread tests: OK");
    return 0;
}
