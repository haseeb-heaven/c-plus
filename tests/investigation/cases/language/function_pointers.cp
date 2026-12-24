#include <stdio.h>

typedef int (*BinOp)(int, int);
static int add(int a, int b) { return a + b; }
static int mul(int a, int b) { return a * b; }
static int apply(BinOp op, int a, int b) { return op(a, b); }

int main(void) {
  BinOp ops[2] = { add, mul };
  printf("%d %d %d\n", ops[0](7, 5), ops[1](7, 5), apply(add, 2, 3));
  return 0;
}
