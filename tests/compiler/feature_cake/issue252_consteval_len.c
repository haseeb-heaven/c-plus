/* Issue #252 additive: compile-time evaluation of the C+ length property.
 * A fixed array's extent and a constant-size allocation's extent are folded
 * into integer constant expressions in the emitted C (no side-table lookup).
 */
#include "cplus/cplus.h"
#include <stdio.h>

int main(void) {
  int fixed[4] = {1, 2, 3, 4};
  _Static_assert(fixed.len == 4, "fixed extent folded");
  int *dyn = (int *)cplus_alloc(sizeof(int) * 3);
  _Static_assert(dyn.len == 3, "allocation extent folded");
  printf("LEN=%d ALLOC=%zu\n", fixed.len, dyn.len);
  return 0;
}
