/* A C+ class may hold STL policy containers as fields.
 * Covers an explicit constructor, a synthesized default constructor and
 * field subscript/method lowering through `this->field`. */
#include <stdio.h>
#include "stdlib/ctl/vector.hp"

class Counter {
    vector<int, arena> values;

    Counter() {
        this->values.push(10);
        this->values.push(20);
    }
    void add(int value) { this->values.push(value); }
    int total() {
        int sum = 0;
        int index;
        for (index = 0; index < (int)this->values.size(); index++)
            sum += this->values[index];
        return sum;
    }
};

class Bag {
    vector<int, pool> items;

    void add(int value) { this->items.push(value); }
    int first() { return this->items[0]; }
};

int main(void) {
    Counter counter = Counter();
    counter.add(30);
    printf("total %d\n", counter.total());

    Bag bag = Bag();
    bag.add(42);
    printf("bag %d\n", bag.first());
    return counter.total() == 60 && bag.first() == 42 ? 0 : 1;
}
