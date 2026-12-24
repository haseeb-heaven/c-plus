#include <stdlib.h>
#include <stdio.h>
int main(void) { int *p = malloc(sizeof(int)); *p = 1; int *q = realloc(p, 8); if (q) { *p = 2; printf("%d %d\n", *p, *q); } return 0; }
