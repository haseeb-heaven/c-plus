/* Direct call to the modelled allocation-size addition with an overflowing
 * pair.  Expected: an Eva alarm on the model's size_t overflow assertion. */
#include <stddef.h>
extern size_t __cplus_checked_size_add(size_t a, size_t b);
int main(void) {
    size_t n = __cplus_checked_size_add((size_t)-1, 1);
    return n == 0 ? 0 : 1;
}
