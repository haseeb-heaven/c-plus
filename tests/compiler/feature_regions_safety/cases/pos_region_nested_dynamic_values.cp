#include "cplus/cplus.h"
#include <stdio.h>
int main(void) {
  volatile size_t outer_bytes = 128u;
  volatile size_t inner_bytes = 64u;
  region outer(outer_bytes) {
    int *a = (int *)cplus_region_alloc(outer, 4 * sizeof(int));
    if (!a) return 1;
    for (int i = 0; i < 4; ++i) a[i] = i + 1;
    region inner(inner_bytes) {
      int *b = (int *)cplus_region_alloc(inner, 3 * sizeof(int));
      if (!b) return 2;
      b[0] = a[0] + a[3];
      b[1] = b[0] * 2;
      b[2] = a[2] - a[1];
      printf("IN %d %d %d\n", b[0], b[1], b[2]);
    }
    printf("OUT %d %d %d %d\n", a[0], a[1], a[2], a[3]);
  }
  return 0;
}
