/* In-range checked shift: the modelled helper returns 16 and the assertion
 * holds.  Expected: Eva finishes with no alarm. */
#include <stdint.h>
extern int64_t __cplus_checked_shl_i64(int64_t a, int64_t b, unsigned bits,
                                       unsigned isSigned);
int main(void) {
    int64_t r = __cplus_checked_shl_i64(1, 4, 32, 1);
    return r == 16 ? 0 : 1;
}
