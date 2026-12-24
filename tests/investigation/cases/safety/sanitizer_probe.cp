#include <stdio.h>
#include <stdlib.h>

int main(void) {
  int *p = (int *)malloc(4 * sizeof(int));
  if (p == NULL) {
    return 1;
  }
  for (int i = 0; i < 4; i++) {
    p[i] = i + 1;
  }
  int sum = p[0] + p[1] + p[2] + p[3];
  free(p);
  printf("asan-ok sum=%d\n", sum);
  return 0;
}
