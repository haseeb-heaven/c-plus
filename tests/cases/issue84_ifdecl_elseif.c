/* Issue #84: an if-declaration followed by an else-if chain must keep its
 * scope-closing brace after the whole chain, not in the middle of it. */
#include "cplus/cplus.h"

static int get(void) { return 0; }

int main(void) {
  if (int x = get(); x > 0) {
    println("branch", "positive", x);
  } else if (x == 0) {
    println("branch", "zero", x);
  } else {
    println("branch", "negative", x);
  }

  if (int y = 2; y > 5)
    println("nope");
  else if (int z = 3; z > 2)
    println("nested", z);
  else
    println("nope2");

  if (int a = 0; a > 0) {
    println("A", a);
  } else if (int b = 1; b == 1) {
    println("B", b);
  } else if (int c = 2; c == 2) {
    println("C", c);
  } else {
    println("D");
  }
  return 0;
}
