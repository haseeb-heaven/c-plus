/* #240: a second free inside a while body is a guaranteed double free. */
#include <stdlib.h>

void f(int n) {
  int *p = malloc(sizeof(int));
  if (!p) return;
  while (n-- > 0) {
    free(p);
    free(p);
  }
}
