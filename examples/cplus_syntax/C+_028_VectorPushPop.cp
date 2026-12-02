/* C+ syntax 028: a push/pop vector with a managed dynamic buffer and an
 * RAII drop() that releases it at scope exit.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   VEC size=2 popped=30 rc=0 first=10
 *   VEC drop size=2 capacity=4
 */
#include <stdio.h>
#include "cplus/cplus.h"

class GrowingVector {
    int *items;
    size_t used_count;
    size_t capacity;

    GrowingVector(void) {
        this->capacity = 4u;
        this->used_count = 0;
        this->items = (int *)cplus_alloc(this->capacity * sizeof(int));
    }

    int push(int incoming_value) {
        if (this->used_count >= this->capacity)
            return -1;
        this->items[this->used_count++] = incoming_value;
        return 0;
    }

    int pop(int *out_value) {
        if (this->used_count == 0 || out_value == (int *)0)
            return -1;
        *out_value = this->items[--this->used_count];
        return 0;
    }

    int at(size_t index) {
        if (index >= this->used_count)
            return -1;
        return this->items[index];
    }

    void drop(void) {
        printf("VEC drop size=%zu capacity=%zu\n", this->used_count, this->capacity);
        cplus_release(this->items);
        this->items = (int *)0;
    }
};

int main(void) {
    GrowingVector readings = GrowingVector();
    int popped_value = 0;
    int popped_rc = 0;
    int first_value = 0;

    readings.push(10);
    readings.push(20);
    readings.push(30);
    popped_rc = readings.pop(&popped_value);
    first_value = readings.at(0);

    printf("VEC size=%zu popped=%d rc=%d first=%d\n", readings.used_count, popped_value, popped_rc,
           first_value);
    return 0; /* GrowingVector.drop() releases the buffer here */
}
