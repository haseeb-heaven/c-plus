/* spec: EXC-6 -- the catch parameter type must be Exception. */
#include <stdio.h>

int main(void) {
    try {
        throw 42;
    } catch (int e) {
        printf("caught %d\n", e);
    }
    return 0;
}
