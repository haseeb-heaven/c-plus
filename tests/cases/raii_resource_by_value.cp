/* Issue #48: a resource class parameter written without '*' is a borrowed
 * reference.  The callee mutates the caller's object; no second owner and
 * no duplicate destructor are created. */
#include <stdio.h>

class Resource {
    int id;
    void drop(void) { this->id = 0; }
    void bump(void) { this->id = this->id + 1; }
    int get(void) { return this->id; }
};

static void consume(Resource r) {
    r.bump();
    printf("consume %d\n", r.get());
}

int main(void) {
    Resource r;
    r.id = 7;
    printf("before %d\n", r.get());
    consume(r);
    printf("after %d\n", r.get());
    return 0;
}
