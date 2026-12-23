/* spec: LIB-4 -- print/println are format-free and dispatch on the argument
 * type. */
#include "cplus/cplus.h"

int main(void) {
    print("a", 1, "b", 2.5);
    println("done");
    return 0;
}
