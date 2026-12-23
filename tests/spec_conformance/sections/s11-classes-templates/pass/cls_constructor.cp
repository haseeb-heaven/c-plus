/* spec: CLS-3 -- constructor declaration and constructor-call sugar. */
#include <stdio.h>

class Counter {
    int value;

    Counter(int start) { this->value = start; }
    void add(int amount) { this->value = this->value + amount; }
    int get(void) { return this->value; }
};

int main(void) {
    Counter c = Counter(10);
    c.add(5);
    printf("counter %d\n", c.get());
    return 0;
}
