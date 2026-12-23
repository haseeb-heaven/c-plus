/* Issue #287: scan() has no boolean conversion, so a _Bool destination is a
 * compile-time error rather than a silent integer read. */
#include "stdlib/ctl/string.hp"

int main(void) {
    _Bool flag = 0;
    scan(flag);
    return 0;
}
