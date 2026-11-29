#include <stddef.h>
/* SAFE: the constant bound 8 matches the 8-element stack array. */
int first_eight(void) {
    int a[8];
    int sum = 0;
    for (size_t i = 0; i < 8; ++i) { a[i] = (int)i; sum += a[i]; }
    return sum;
}

int main(void) { return 0; }
