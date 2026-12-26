#include <stdio.h>
int main(int argc, char **argv) {
    (void)argv;
    long long x = argc > 1 ? (1LL << 30) : 1LL;
    long long r = x << argc;
    printf("%lld\n", r);
    return 0;
}
