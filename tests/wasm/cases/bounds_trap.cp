#include <stdio.h>
static volatile int bad_index = 7;
int main(void) {
  int values[4] = {0, 1, 2, 3};
  printf("in %d\n", values[3]);
  fflush(stdout);
  printf("out %d\n", values[bad_index]);
  return 0;
}
