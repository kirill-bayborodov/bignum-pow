/**
 * @file test_bignum_pow_runner.c
 * @brief Distribution integration smoke test for bignum_pow.
 * @details The runner includes only the public header and verifies that the
 * packaged implementation computes a known exact power.
 */
#include "bignum_pow.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    bignum_t base = {0};
    bignum_t result = {0};
    base.len = 1U;
    base.words[0] = 2U;
    assert(bignum_pow(&base, 10U, &result) == BIGNUM_POW_SUCCESS);
    assert(result.len == 1U && result.words[0] == 1024U);
    puts("bignum_pow distribution runner: OK");
    return 0;
}
