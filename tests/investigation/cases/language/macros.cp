#include <stdio.h>

#define CAT(a, b) a##b
#define STR(x) #x
#define XSTR(x) STR(x)
#define BOOST(x) ((x) * 2 + 1)
#define SUM3(a, b, c) ((a) + (b) + (c))
#define LOG(fmt, ...) printf(fmt, __VA_ARGS__)

int main(void) {
  int CAT(my, var) = BOOST(20);
  int x = myvar;
  LOG("x=%d %s %d\n", x, XSTR(myvar), SUM3(1, 2, 3));
  return 0;
}
