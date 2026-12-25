#include <stdlib.h>
int f(void) { int *p = malloc(sizeof(int)); if (!p) return -1; *p = 1; int v = *p; free(p); return v; }
int main(void) { return f() == 1 ? 0 : 1; }
