/* #240: field-sensitive release state must be live inside an if arm. */
#include <stdlib.h>

struct S { int *p; };

void f(int cond) {
  struct S s;
  s.p = malloc(sizeof(int));
  if (cond) {
    free(s.p);
    free(s.p);
  }
}
