/* Calls the C+ narrowing runtime helper directly.  The verification model
 * does not cover it, so the backend must report UNSUPPORTED instead of
 * treating the unmodelled function as unconstrained.
 * Expected: UNSUPPORTED with the unmodelled entry point named. */
#include <stdint.h>

extern int64_t __cplus_checked_narrow_i64(uint64_t value, unsigned sb,
                                          unsigned ss, unsigned db,
                                          unsigned ds);

int main(void) {
    return (int)__cplus_checked_narrow_i64(300, 32, 1, 8, 1);
}
