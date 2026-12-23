/* spec: EXC-1 -- throw of an integer value, caught as Exception with e.code. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    try {
        throw 42;
    } catch (Exception e) {
        printf("caught %d\n", e.code);
    }
    return 0;
}
