#include <stdio.h>
#include <stddef.h>
#include <stdalign.h>

struct Aligned { alignas(16) int data[4]; int tag; };
struct Init { int a; int b; int c; };

int main(void) {
  struct Init x = { .c = 3, .a = 1 };
  struct Aligned al = { .data = { 1, 2, 3, 4 }, .tag = 9 };
  printf("x=%d,%d,%d align=%zu tag=%d sum=%d\n", x.a, x.b, x.c, alignof(struct Aligned), al.tag, al.data[0] + al.data[3]);
  return 0;
}
