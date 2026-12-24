#include <stdio.h>

static int add1(int x) { return x + 1; }

int main(void) {
  int (*fn)(int) = add1;
  printf("%d\n", fn(41));
  return 0;
}
