/* Unsigned wraparound is defined behaviour.  A positive control: Eva must
 * not report an alarm for it (no false positive on defined arithmetic). */
#include <assert.h>

int main(void) {
    unsigned x = 4294967295u;
    unsigned y = x + 1u;
    assert(y == 0u);
    return 0;
}
