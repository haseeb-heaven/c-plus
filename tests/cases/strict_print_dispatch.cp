/* Regression: --strict must accept print()/println() with variable operands.
 *
 * The variadic print/scan dispatch used `_Generic((x) + 0, ...)`, and that
 * `+ 0` is runtime arithmetic inside a macro expansion.  STRICT refuses to
 * certify un-instrumentable macro arithmetic, so every print/println call
 * with a variable operand failed with [CPLUS-FFI] "arithmetic in a macro
 * expansion".  The integer types are now enumerated in _Generic directly.
 *
 * Run with --strict: this file only compiles when the dispatch is fixed. */
#include <stdbool.h>
#include <stdio.h>

#include "cplus/cplus.h"

int main(void) {
    int small = 7;
    unsigned int count = 3u;
    long big = 9000000000L;
    double ratio = 2.5;
    char letter = 'Q';
    bool flag = true;
    const char *text = "dispatch";

    println("int", small);
    println("uint", count, "long", big);
    println("double", ratio, "char", letter);
    println("bool", flag, "str", text);
    return 0;
}
