#include "cplus/cplus.h"
#include <stdio.h>
int main(void) {
  region outer(128) {
    int *saved;
    region inner(64) {
      int *p = (int *)cplus_region_alloc(inner, sizeof(int));
      saved = p;
    }
    (void)saved;
  }
  return 0;
}
