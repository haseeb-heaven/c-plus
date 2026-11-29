/* Issue #252 ownership transfer (negative): the moved-from owner is empty. */
#include "cplus/cplus.h"
int main(void) {
  int value = 7;
  int *_Owner p = &value;
  int *a = cplus_move(p);
  *p = 9;
  (void)a;
  return value;
}
