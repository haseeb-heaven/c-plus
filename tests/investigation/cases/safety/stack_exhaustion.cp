#include <stdio.h>

static long descend(long n) {
  volatile long marker = n;
  if (marker == 0) {
    return 0;
  }
  return 1 + descend(n - 1);
}

int main(void) {
  printf("%ld\n", descend(-1));
  return 0;
}
