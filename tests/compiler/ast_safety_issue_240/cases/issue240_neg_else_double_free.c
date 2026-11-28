/* #240: the else arm is forked from the pre-branch release state. */
#include <stdlib.h>

void f(int cond) {
  int *p = malloc(sizeof(int));
  if (!p) return;
  if (cond)
    *p = 1;
  else {
    free(p);
    free(p);
  }
}
