/* Regression: a bare println() with no values must emit exactly one newline.
 *
 * cplus_print_flush() wrote the terminator with `buf[n] = '\n'` where `n` was
 * the buffered byte count.  With no appended values the per-thread buffer is
 * never allocated, so `n == 0` indexed a NULL buffer and the program crashed.
 * The empty-line case now grows the buffer through the checked append path.
 *
 * This also pins the print()/println() split: print() leaves the cursor on the
 * line and println() ends it. */
#include <stdio.h>

#include "cplus/cplus.h"

int main(void) {
    println();
    print("a");
    print("b");
    println();
    println();
    print("last");
    return 0;
}
