/* spec: EXC-6, DIV -- a catch parameter that is not Exception is accepted and
 * reinterprets the Exception (issue #337). Recorded, not required to pass. */
#include <stdio.h>

int main(void) {
    try {
        throw 42;
    } catch (int e) {
        printf("caught %d\n", e);
    }
    return 0;
}
