/* spec: LIB-4 -- scan reads into the named objects (no address-of). */
#include "cplus/cplus.h"

int main(void) {
    int n = 0;
    scan(n);
    println("n", n);
    return 0;
}
