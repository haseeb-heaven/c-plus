/* #240: release state must be live inside a do body. */
#include <stdlib.h>

void f(int n) {
  int *p = malloc(sizeof(int));
  if (!p) return;
  do {
    free(p);
    *p = n;
  } while (--n > 0);
}
