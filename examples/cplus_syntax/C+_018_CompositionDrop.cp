/* C+_018_CompositionDrop.cp - ADVANCED: class composition (C+ has no
 * inheritance) with a nested resource member and drop chaining.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   reading 7 x 3
 *   outer drop 21
 *   inner drop 7
 */
#include "cplus/cplus.h"

resource struct Measurement {
    int sample_value;
};

void Measurement_drop(Measurement *self) {
    println("inner drop", self->sample_value);
    self->sample_value = 0;
}

class Reading {
    Measurement primary;
    int scale_factor;

    Reading(int incoming_value, int incoming_scale) {
        this->primary.sample_value = incoming_value;
        this->scale_factor = incoming_scale;
    }

    int total(void) {
        return this->primary.sample_value * this->scale_factor;
    }

    void drop(void) {
        println("outer drop", this->total());
        Measurement_drop(&this->primary);
    }
};

int main(void) {
    Reading composite = Reading(7, 3);
    println("reading", composite.primary.sample_value, "x", composite.scale_factor);
    return 0; /* Reading.drop() runs here and chains to Measurement_drop */
}
