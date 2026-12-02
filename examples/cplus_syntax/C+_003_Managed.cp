/* C+ syntax 003: managed allocations + cplus_new/cplus_new_array + RAII drop.
 * Expected output:
 *   pair 7 9
 *   array 3 5 7 len 3
 *   guard 99
 *   RAII drop 99
 */
#include "cplus/cplus.h"

struct Pair {
    int a;
    int b;
};

resource struct Guard {
    int id;
};

void Guard_drop(Guard *g) {
    if (g->id) {
        println("RAII drop", g->id);
        g->id = 0;
    }
}

int main(void) {
    managed struct Pair *p = cplus_new(struct Pair);
    managed int *a = cplus_new_array(int, 3);
    p->a = 7;
    p->b = 9;
    a[0] = 3;
    a[1] = 5;
    a[2] = 7;
    println("pair", p->a, p->b);
    println("array", a[0], a[1], a[2], "len", a.len);
    {
        Guard g = {99};
        println("guard", g.id);
    }
    return 0; /* p and a are released here; Guard_drop already ran */
}
