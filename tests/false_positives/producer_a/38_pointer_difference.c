#include <stddef.h>
/* SAFE: both pointers point into the same array, so the difference is defined. */
ptrdiff_t distance(const int *a, size_t n) { return (a + n) - a; }

int main(void) { return 0; }
