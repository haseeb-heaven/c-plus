/* #240: a branch that returns cannot leak a may-release to the join. */
#include <stdlib.h>

void f(int cond) {
  int *p = malloc(sizeof(int));
  if (!p) return;
  if (cond) { free(p); return; }
  *p = 1;
  free(p);
}
