// Auto-runtime control: no safety violation at all, and a non-zero exit
// status of its own.  With and without --auto-runtime this program must print
// byte-identical stdout and exit with the same code; the flag is inert.
#include "cplus/cplus.h"

int main(void) {
  int values[4] = {1, 2, 3, 4};
  int total = 0;
  int i;
  for (i = 0; i < 4; i = i + 1) {
    total = total + values[i];
  }
  println("total", total);
  return 3;
}
