/* C+_038_SafeCAbiWrapper.cp - ADVANCED: a C+ class wraps a plain C struct
 * without changing its ABI layout; the wrapper adds a bounds check and
 * keeps all extra state out of the C struct.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact):
 *   ABI count=7 accepted=1 rejected=0 bytes=8
 */
#include <stdio.h>
#include "cplus/cplus.h"

typedef struct Measurement {
    int sample_count;
    int maximum_count;
} Measurement;

_Static_assert(sizeof(Measurement) == 2 * sizeof(int),
               "C struct layout must stay unchanged");

class SafeMeasurement {
    Measurement *wrapped_measurement;

    SafeMeasurement(Measurement *source_measurement) {
        this->wrapped_measurement = source_measurement;
    }

    int accept(int extra_samples) {
        int candidate_count = this->wrapped_measurement->sample_count +
                              extra_samples;
        if (candidate_count > this->wrapped_measurement->maximum_count) {
            return 0;
        }
        this->wrapped_measurement->sample_count = candidate_count;
        return 1;
    }

    int sample_count(void) {
        return this->wrapped_measurement->sample_count;
    }
};

int main(void) {
    Measurement plain_measurement = {4, 10};
    SafeMeasurement safe_wrapper = SafeMeasurement(&plain_measurement);
    int accepted_result = safe_wrapper.accept(3);
    int rejected_result = safe_wrapper.accept(9);
    printf("ABI count=%d accepted=%d rejected=%d bytes=%zu\n",
           safe_wrapper.sample_count(), accepted_result, rejected_result,
           sizeof(Measurement));
    return 0;
}
