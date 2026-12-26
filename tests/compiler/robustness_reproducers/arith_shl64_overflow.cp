#include <stdio.h>
int main(int argc, char **argv) {
    (void)argv;
    long long x = argc > 1 ? (1LL << 62) : 1LL;
    long long r = x << (argc + 1);
    printf("%lld\n", r);
    return 0;
}
