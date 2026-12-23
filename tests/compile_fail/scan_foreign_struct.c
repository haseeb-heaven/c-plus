/* Issue #287: a struct destination is only valid when it is a CTL
 * string<policy> wrapper; any other struct is a compile-time error. */
#include "stdlib/ctl/string.hp"

struct point {
    int x;
    int y;
};

int main(void) {
    struct point p;
    scan(p);
    return 0;
}
