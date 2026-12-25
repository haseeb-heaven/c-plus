/* Direct call to the modelled checked-division helper with a zero divisor.
 * Expected: an Eva alarm on the model's division-by-zero assertion. */
#include <stdint.h>
extern int64_t __cplus_checked_div_i64(int64_t a, int64_t b, unsigned bits,
                                       unsigned isSigned);
int main(void) {
    return (int)__cplus_checked_div_i64(10, 0, 32, 1);
}
