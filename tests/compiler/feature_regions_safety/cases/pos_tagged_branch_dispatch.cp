#include "cplus/cplus.h"
#include <stdio.h>
@tagged union Msg { int code; double value; };
int main(void) {
  @tagged union Msg m;
  volatile int use_code = 1;
  if (use_code) { m.code = 7; } else { m.value = 2.5; }
  if (use_code) { printf("CODE=%d\n", m.code); }
  else { printf("VALUE=%.1f\n", m.value); }
  return 0;
}
