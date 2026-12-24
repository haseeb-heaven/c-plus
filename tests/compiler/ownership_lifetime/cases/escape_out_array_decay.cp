#include <stdio.h>
static void leak(int **out) { int arr[2] = {1, 2}; *out = arr; }
int main(void) { int d = 0; int *p = &d; leak(&p); printf("%d\n", *p); return 0; }
