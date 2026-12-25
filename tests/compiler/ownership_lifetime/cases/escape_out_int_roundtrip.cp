#include <stdint.h>
static void leak(int **out) { int local = 5; uintptr_t u = (uintptr_t)&local; *out = (int *)u; }
int main(void) { int d = 0; int *p = &d; leak(&p); return 0; }
