/* Issue #252 struct field borrowing (negative): borrow outlives the owner. */
#include <stdlib.h>
struct S { int *p; };
int main(void) {
  struct S s;
  s.p = (int *)malloc(sizeof(int));
  int *b = s.p;
  free(s.p);
  return *b;
}
