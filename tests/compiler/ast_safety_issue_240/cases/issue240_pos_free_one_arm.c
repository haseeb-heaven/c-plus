/* #240: a free in the then arm is not a definite release in the else arm. */
#include <stdlib.h>

void f(int cond) {
  int *p = malloc(sizeof(int));
  if (!p) return;
  if (cond)
    free(p);
  else
    *p = 1;
}
