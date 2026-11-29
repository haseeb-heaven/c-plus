/* Issue #252 ownership transfer (positive): one _Owner transfer is clean. */
#include "cplus/cplus.h"
int main(void) {
  int value = 7;
  int *_Owner p = &value;
  int *a = cplus_move(p);
  return *a == 7 ? 0 : 1;
}
