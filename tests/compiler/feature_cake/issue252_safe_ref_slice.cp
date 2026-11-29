/* Issue #252 additive: existing safe-reference / checked-slice spellings.
 * A borrowed view and annotated slice parameters erase to plain C
 * while keeping the nonnull/bounds runtime hooks.
 */
#include "cplus/cplus.h"
#include <stdio.h>

static int first(int *@notnull p) { return *p; }
static int at(int *@numelts(n) p, size_t n, int i) { return p[i]; }

int main(void) {
  int a[] = {2, 4, 6};
  int *_View v = &a[0];
  printf("V=%d FIRST=%d AT=%d\n", *v, first(&a[0]), at(a, a.len, 2));
  return 0;
}
