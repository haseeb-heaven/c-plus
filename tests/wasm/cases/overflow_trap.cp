#include <stdio.h>
#include <limits.h>
int main(int argc, char **argv) {
  (void)argv;
  int a = INT_MAX;
  int b = argc;
  printf("start\n");
  fflush(stdout);
  int c = a + b;
  printf("c=%d\n", c);
  return 0;
}
