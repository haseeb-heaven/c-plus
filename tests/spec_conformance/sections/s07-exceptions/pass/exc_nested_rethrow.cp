/* spec: EXC-4 -- a throw inside a catch clause reaches the next handler. */
#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    try {
        try {
            throw 1;
        } catch (Exception e) {
            printf("inner %d\n", e.code);
            throw 2;
        }
    } catch (Exception e) {
        printf("outer %d\n", e.code);
    }
    return 0;
}
