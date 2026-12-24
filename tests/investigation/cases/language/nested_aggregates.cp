#include <stdio.h>

enum Color { RED, GREEN = 5, BLUE };
union Value { int i; unsigned char bytes[4]; };
struct Point { int x; int y; };
struct Shape { enum Color color; struct Point origin; union Value v; };

int main(void) {
  struct Shape s = { BLUE, { 1, 2 }, { .i = 0x01020304 } };
  printf("%d %d %d %d\n", (int)s.color, s.origin.x, s.origin.y, s.v.i);
  return 0;
}
