#include <stdio.h>
int main(int argc, char **argv) {
    (void)argv;
    volatile double d = argc > 1 ? 9223372036854775808.0 : 1.0;
    unsigned long long u = (unsigned long long)d;
    printf("%llu\n", u);
    return 0;
}
