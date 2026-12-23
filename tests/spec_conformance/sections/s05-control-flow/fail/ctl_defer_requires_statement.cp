/* spec: CTL-4 -- a deferred block may not jump out of its own cleanup. */
#include <stdio.h>

int main(void) {
    for (int i = 0; i < 2; i++) {
        defer { break; }
    }
    return 0;
}
