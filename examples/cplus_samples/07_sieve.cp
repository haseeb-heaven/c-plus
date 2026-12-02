#include "gs.hp"

/* Inspired by Goose 07_sieve: a tight byte-flag sieve with wrapping checksum.
 * Original C+ code. Timing is deliberately omitted so output is deterministic. */
#define SIEVE_N 10000000
#define SIEVE_MAX_PRIMES 700000

int main(void) {
    managed unsigned char *flags = cplus_new_array(unsigned char, SIEVE_N + 1);
    managed int *primes = cplus_new_array(int, SIEVE_MAX_PRIMES);
    int by_last_digit[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    int nprimes = 0;
    int twins = 0;
    uint32_t hash = 0u;
    int i;
    int j;
    int k;

    memset(flags, 1, (size_t)(SIEVE_N + 1));
    flags[0] = 0u;
    flags[1] = 0u;

    i = 2;
    while (i * i <= SIEVE_N) {
        if (flags[i] != 0u) {
            j = i * i;
            while (j <= SIEVE_N) {
                flags[j] = 0u;
                j += i;
            }
        }
        i++;
    }

    for (k = 2; k <= SIEVE_N; k++) {
        if (flags[k] != 0u && nprimes < SIEVE_MAX_PRIMES) {
            primes[nprimes++] = k;
            by_last_digit[k % 10]++;
        }
    }
    for (k = 1; k < nprimes; k++)
        if (primes[k] - primes[k - 1] == 2)
            twins++;
    for (k = 0; k < nprimes; k++)
        hash = hash * 31u + (uint32_t)primes[k];

    printf("sieve %d primes up to %d\n", nprimes, SIEVE_N);
    printf("sieve last ten [");
    for (k = nprimes - 10; k < nprimes; k++)
        printf("%s%d", k == nprimes - 10 ? "" : ", ", primes[k]);
    printf("]\n");
    printf("sieve twin pairs %d\n", twins);
    printf("sieve by last digit [");
    for (k = 0; k < 10; k++)
        printf("%s%d", k ? ", " : "", by_last_digit[k]);
    printf("]\n");
    printf("sieve hash %u\n", hash);
    return 0;
}
