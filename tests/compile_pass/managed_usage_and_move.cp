#include "cplus/cplus.h"

/* P1.6 managed-memory lowering audit (compile-pass): the documented correct
 * usage must compile and run cleanly -- a `managed` local is released exactly
 * once automatically at scope exit, so it must NOT also be released by hand;
 * ownership can be transferred out with cplus_move (source zeroed, no double
 * release at scope exit). */
int main(void) {
    managed int *p = cplus_new(int);
    if (!p)
        return 1;
    *p = 5;
    int v = *p;
    if (v != 5)
        return 2;

    managed int *q = cplus_new_array(int, 4);
    if (!q)
        return 3;
    q[0] = 7;
    q[3] = 9;
    int moved = q[0] + q[3];   /* 16 */
    /* transfer ownership out so q's destructor is a no-op */
    int *owned = cplus_move(q);
    int sum = moved + owned[0];
    cplus_release(owned);
    return sum == 23 ? 0 : 4;
}
