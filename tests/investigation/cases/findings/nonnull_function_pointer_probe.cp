#include <stdio.h>
#include <stddef.h>

typedef int (*Op)(int, int);
static int add(int a, int b) { return a + b; }

int main(void) {
  Op op = NULL;
  op = add;
  printf("%d\n", op(2, 3));
  return 0;
}
