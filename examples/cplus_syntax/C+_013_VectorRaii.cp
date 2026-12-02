/* C+_013_VectorRaii.cp - ADVANCED: Vec(T)-style vector class with push/pop,
 * checked access and RAII drop() at scope exit.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   size 1 popped 22
 *   RAII drop 1
 */
#include "cplus/cplus.h"

#define Vec(ElementType) ManagedVector

class ManagedVector {
    int stored_values[8];
    int used_count;

    ManagedVector(void) {
        this->used_count = 0;
    }

    int push(int incoming_value) {
        if (this->used_count >= 8)
            return -1;
        this->stored_values[this->used_count++] = incoming_value;
        return 0;
    }

    int pop(int *out_value) {
        if (this->used_count == 0 || out_value == (int *)0)
            return -1;
        *out_value = this->stored_values[--this->used_count];
        return 0;
    }

    void drop(void) {
        println("RAII drop", this->used_count);
    }
};

_Static_assert(sizeof(Vec(int)) == sizeof(ManagedVector), "Vec(int) alias");

int main(void) {
    ManagedVector managed_values = ManagedVector();
    managed_values.push(11);
    managed_values.push(22);

    int popped_value = 0;
    managed_values.pop(&popped_value);
    println("size", managed_values.used_count, "popped", popped_value);
    return 0; /* ManagedVector.drop() runs here */
}
