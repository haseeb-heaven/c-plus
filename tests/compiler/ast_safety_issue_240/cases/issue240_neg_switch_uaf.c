/* #240: release state must be live inside a switch case. */
#include <stdlib.h>

void f(int tag) {
  int *p = malloc(sizeof(int));
  if (!p) return;
  switch (tag) {
  case 1:
    free(p);
    *p = tag;
    break;
  default:
    break;
  }
}
