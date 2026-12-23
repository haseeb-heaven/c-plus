/* spec: CTL-4, CTL-5 -- defer takes one statement; a braced block that also
 * tries to break is rejected. */
#include <stdio.h>

int main(void) {
    for (int i = 0; i < 2; i++) {
        defer { break; }
    }
    return 0;
}
