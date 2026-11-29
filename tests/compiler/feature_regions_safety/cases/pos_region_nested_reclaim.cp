#include "cplus/cplus.h"
#include <stdio.h>
static void nested_reclaim(void) {
  region outer(128) {
    int *a = (int *)cplus_region_alloc(outer, 2 * sizeof(int));
    if (!a) return;
    a[0] = 11; a[1] = 22;
    int carried = 0;
    region inner(64) {
      int *b = (int *)cplus_region_alloc(inner, 2 * sizeof(int));
      if (!b) return;
      b[0] = 33; b[1] = 44;
      int early = a[0] + b[0];
      carried = early;
      printf("INNER %d %d\n", b[0], b[1]);
    }
    int *c = (int *)cplus_region_alloc(outer, sizeof(int));
    if (!c) return;
    *c = a[0] + a[1];
    int result = *c;
    printf("OUTER %d %d %d %d\n", a[0], a[1], carried, result);
  }
}
int main(void) { nested_reclaim(); return 0; }
