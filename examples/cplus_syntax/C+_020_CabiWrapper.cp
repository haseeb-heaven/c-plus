/* C+_020_CabiWrapper.cp - ADVANCED: safe C+ class wrapper over a plain C
 * struct; the C ABI layout is unchanged (two ints, verified by assertion).
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   WRAPPER sum=14 x=5 y=9 struct_bytes=8
 *   wrapper drop 14
 */
#include <stdio.h>
#include "cplus/cplus.h"

typedef struct Coordinate {
    int horizontal;
    int vertical;
} Coordinate;

_Static_assert(sizeof(Coordinate) == 2 * sizeof(int), "C layout unchanged");

class SafeCoordinate {
    Coordinate *wrapped_value;

    SafeCoordinate(Coordinate *source_value) {
        this->wrapped_value = source_value;
    }

    int sum(void) {
        return this->wrapped_value->horizontal + this->wrapped_value->vertical;
    }

    void shift(int horizontal_delta, int vertical_delta) {
        this->wrapped_value->horizontal += horizontal_delta;
        this->wrapped_value->vertical += vertical_delta;
    }

    void drop(void) {
        println("wrapper drop", this->sum());
    }
};

int main(void) {
    Coordinate plain_value = {3, 4};
    SafeCoordinate safe_wrapper = SafeCoordinate(&plain_value);

    safe_wrapper.shift(2, 5);
    printf("WRAPPER sum=%d x=%d y=%d struct_bytes=%zu\n", safe_wrapper.sum(),
           plain_value.horizontal, plain_value.vertical, sizeof(Coordinate));
    return 0;
}
