/* Issue #337: C+ has a single `Exception` type, so `catch (T e)` with any
 * other type must be rejected instead of binding an `Exception` as a `T`. */
#include "cplus/cplus.h"

int main(void) {
  try {
    throw 42;
  } catch (int e) {
    println("caught", e);
  }
  return 0;
}
