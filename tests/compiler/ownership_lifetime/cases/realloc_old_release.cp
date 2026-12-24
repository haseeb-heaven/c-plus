#include <stdlib.h>
int main(void) { int *p = malloc(sizeof(int)); int *q = realloc(p, 8); free(p); free(q); return 0; }
