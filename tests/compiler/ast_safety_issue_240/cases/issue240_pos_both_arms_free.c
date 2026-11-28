/* #240: both arms release the owner; no leak and no double free. */
#include <stdlib.h>

void f(int cond) {
  int *p = malloc(sizeof(int));
  if (!p) return;
  if (cond)
    free(p);
  else
    free(p);
}
