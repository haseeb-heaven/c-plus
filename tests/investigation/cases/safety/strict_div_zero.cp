#include <stdio.h>

static int divide(int dividend, int divisor) {
  return dividend / divisor;
}

int main(void) {
  printf("%d\n", divide(10, 2));
  return 0;
}
