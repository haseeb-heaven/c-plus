#include <stdio.h>
/* SAFE: the function pointer targets a regular function with a matching type. */
typedef int (*op_fn)(int, int);
static int add(int a, int b) { return a + b; }
int apply(op_fn op, int a, int b) { return op ? op(a, b) : 0; }
int main(void) { printf("%d\n", apply(add, 2, 3)); return 0; }
