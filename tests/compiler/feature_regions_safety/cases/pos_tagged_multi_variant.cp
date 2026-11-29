#include "cplus/cplus.h"
#include <stdio.h>
@tagged union Value { int i; double d; char c; };
int main(void) {
  @tagged union Value a;
  @tagged union Value b;
  a.d = 2.5;
  b.c = 'z';
  printf("A=%.1f B=%c\n", a.d, b.c);
  a.i = 9;
  printf("A=%d\n", a.i);
  return 0;
}
