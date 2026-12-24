#include <stdio.h>
#include <stdlib.h>

int main(void) {
  int *buf = (int *)malloc(4 * sizeof(int));
  if (buf == NULL) {
    return 1;
  }
  for (int i = 0; i < 4; i++) {
    buf[i] = i + 1;
  }
  int *grown = (int *)realloc(buf, 8 * sizeof(int));
  if (grown == NULL) {
    free(buf);
    return 1;
  }
  for (int i = 4; i < 8; i++) {
    grown[i] = i + 1;
  }
  int total = 0;
  for (int i = 0; i < 8; i++) {
    total += grown[i];
  }
  printf("total=%d\n", total);
  free(grown);
  return 0;
}
