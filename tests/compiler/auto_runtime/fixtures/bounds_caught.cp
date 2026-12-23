// The shape reported in issue #309: an array index the compiler cannot fold,
// so the bounds violation is reached at run time through __cplus_bounds_check.
// With --auto-runtime the violation is caught as C+ exception 101 and the
// handler can read a stable copy of the message; execution then continues.
#include "cplus/cplus.h"

static volatile int idx = 5;

int main(void) {
  int a[2] = {1, 2};
  println("start");
  try {
    println("in try", a[idx]);
  } catch (Exception ex) {
    println("caught", ex.code);
    println("msg", ex.message);
  }
  println("after try");
  return 0;
}
