/* Calls the C+ narrowing runtime helper directly with a value that does not
 * fit in a signed 8-bit destination.  The model covers the helper's abort
 * condition, so Eva must raise an alarm on that assertion.
 * Expected: FAIL (an alarm, not a proof). */
#include <stdint.h>

extern int64_t __cplus_checked_narrow_i64(uint64_t value, unsigned sb,
                                          unsigned ss, unsigned db,
                                          unsigned ds);

int main(void) {
    return (int)__cplus_checked_narrow_i64(300, 32, 1, 8, 1);
}
