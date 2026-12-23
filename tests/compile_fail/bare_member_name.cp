/* A method body must name its own fields as this->field (#323).
 * A bare member name is not an implicit member access: it resolves to file
 * scope, so it is an undeclared identifier when no such symbol exists there. */
#include <stdio.h>

class Counter {
    int value;
public:
    Counter() { this->value = 0; }
    int get(void) { return value; }
};

int main(void) {
    Counter c = Counter();
    printf("%d\n", c.get());
    return 0;
}
