#include <stddef.h>
int *g = NULL;
int main(void) { g = &g; return 0; }
