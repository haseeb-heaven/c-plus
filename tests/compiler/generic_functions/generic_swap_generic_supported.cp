#include <stdio.h>

static void swap_int(int *a, int *b) { int t = *a; *a = *b; *b = t; }
static void swap_double(double *a, double *b) { double t = *a; *a = *b; *b = t; }
#define SWAP(a, b) _Generic((a), int: swap_int, double: swap_double)(&(a), &(b))

int main(void) {
    int i1 = 1, i2 = 2;
    double d1 = 1.5, d2 = 2.5;
    SWAP(i1, i2);
    SWAP(d1, d2);
    printf("i=%d,%d d=%.1f,%.1f\n", i1, i2, d1, d2);
    return 0;
}
