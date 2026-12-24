#include <stdio.h>
static int *g;
static void leak(void) { int local = 5; g = &local; }
int main(void) { leak(); printf("%d\n", *g); return 0; }
