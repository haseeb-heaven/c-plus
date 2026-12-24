#include <stdio.h>
#include <stdarg.h>

static int sum(int count, ...) {
  va_list ap;
  va_start(ap, count);
  int total = 0;
  for (int i = 0; i < count; i++) {
    total += va_arg(ap, int);
  }
  va_end(ap);
  return total;
}

int main(void) {
  printf("%d\n", sum(4, 10, 20, 30, 40));
  return 0;
}
