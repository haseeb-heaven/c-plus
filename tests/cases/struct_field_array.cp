#include <stdio.h>
typedef struct { long e[128]; } Big;
typedef struct { int e[3]; } Small;
int main(void) {
    Big big = {0};
    Small small = {0};
    big.e[127] = 7;
    small.e[2] = 3;
    printf("%ld %d\n", big.e[127], small.e[2]);
    return 0;
}
