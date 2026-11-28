/* #240: the issue reproducer - UAF and double free inside if (p). */
#include <stdlib.h>

int f(void) {
  int *p = (int *)malloc(sizeof(int));
  if (p) {
    free(p);
    *p = 42;
    free(p);
  }
  return 0;
}
