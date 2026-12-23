// The same run-time bounds violation with --auto-runtime but no handler.
// The flag must never turn a fatal violation into silent continuation: the
// diagnostic is printed and the process still aborts (SIGABRT, exit 134, the
// exit status this violation has without the flag too).
#include "cplus/cplus.h"

static volatile int idx = 5;

int main(void) {
  int a[2] = {1, 2};
  println("start");
  println("unreachable", a[idx]);
  return 0;
}
