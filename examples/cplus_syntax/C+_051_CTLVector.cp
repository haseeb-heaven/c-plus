/* C+ syntax 051: vendored CTL vector owned by a C+ class; RAII drop()
 * releases it once, and checked_at() is a checked API wrapper.
 * Build: c+ <file> --legacy-c --sanitize=none -Ithird_party/ctl -o /tmp/syn
 * Expected stdout (exact):
 *   VECTOR size 3 first 10 middle 20 last 30
 *   CHECKED index_3 missing
 *   VECTOR dropped 1
 */
#include "cplus/cplus.h"
#define POD
#define T int
#include <ctl/vector.h>
class CtlVector {
    vec_int items;
    int released;

    CtlVector(void) {
        this->items = vec_int_init();
        this->released = 0;
    }

    void append(int incoming_value) {
        vec_int_push_back(&this->items, incoming_value);
    }

    int checked_at(size_t index, int *out_value) {
        if (index >= vec_int_size(&this->items)) return -1;
        *out_value = *vec_int_at(&this->items, index);
        return 0;
    }

    size_t size(void) { return vec_int_size(&this->items); }

    void drop(void) {
        if (this->released) return;
        this->released = 1;
        vec_int_free(&this->items);
        println("VECTOR dropped", 1);
    }
};

int main(void) {
    CtlVector numbers = CtlVector();
    numbers.append(10);
    numbers.append(20);
    numbers.append(30);
    int first_value = 0;
    int middle_value = 0;
    int last_value = 0;
    int missing_value = 0;
    numbers.checked_at(0, &first_value);
    numbers.checked_at(1, &middle_value);
    numbers.checked_at(numbers.size() - 1, &last_value);
    int missing_status = numbers.checked_at(3, &missing_value);
    println("VECTOR size", numbers.size(), "first", first_value,
            "middle", middle_value, "last", last_value);
    if (missing_status != 0) println("CHECKED index_3 missing");
    return 0;   /* CtlVector.drop() runs at scope exit */
}
