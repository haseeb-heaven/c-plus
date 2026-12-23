/* spec: LIB-4 -- print_fmt substitutes values for {} placeholders. */
#include "cplus/cplus.h"

int main(void) {
    println_fmt("x={} y={}", 1, 2);
    return 0;
}
