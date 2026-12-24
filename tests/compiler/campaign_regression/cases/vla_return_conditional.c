/* VLA lifetime escape through a conditional return. */
#include <stddef.h>
int *cond_vla(size_t n, int c) {
  int a[n], b[n];
  a[0] = 1; b[0] = 2;
  return c ? a : b;
}
int main(void) { return 0; }
