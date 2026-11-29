#include "cplus/cplus.h"
#include <stdio.h>
int main(void) {
  region outer(256) {
    int *live = (int *)cplus_region_alloc(outer, sizeof(int));
    if (!live) return 1;
    *live = 9001;
    int *anchor = live;
    region inner_a(64) {
      int *tmp = (int *)cplus_region_alloc(inner_a, 4 * sizeof(int));
      if (!tmp) return 2;
      tmp[0] = 1; tmp[3] = 4;
    }
    region inner_b(64) {
      int *tmp = (int *)cplus_region_alloc(inner_b, 4 * sizeof(int));
      if (!tmp) return 3;
      tmp[0] = 8;
    }
    int *after = (int *)cplus_region_alloc(outer, sizeof(int));
    if (!after) return 4;
    *after = 1234;
    printf("STABLE %d %d %d %d\n",
           anchor == live ? 1 : 0,
           *live == 9001 ? 1 : 0,
           *anchor,
           after != live ? 1 : 0);
  }
  return 0;
}
