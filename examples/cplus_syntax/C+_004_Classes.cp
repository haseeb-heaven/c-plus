/* C+ syntax 004: class, methods, this, constructor/destructor.
 * Expected output:
 *   ctor 2 3
 *   sum 5
 *   after add 8
 *   drop 8
 */
#include "cplus/cplus.h"
class Counter {
    int x;
    int y;
    Counter(int a, int b) { this->x = a; this->y = b; print("ctor", a, b); }
    int sum(void) { return this->x + this->y; }
    void add(int n) { this->x += n; }
    void drop(void) { print("drop", this->sum()); }
};
int main(void) {
    Counter c = Counter(2, 3);
    print("sum", c.sum());
    c.add(3);
    print("after add", c.sum());
    return 0;   /* c.drop() runs at scope exit */
}
