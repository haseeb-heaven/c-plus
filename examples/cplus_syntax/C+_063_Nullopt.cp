/* C+ syntax 063: the nullopt sentinel and the remaining typed optional
 * variants.  nullopt is a static const int (0), the C+ stand-in for
 * std::nullopt / nullopt_t; has_value() == nullopt is the emptiness test.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   SENTINEL 0 1 7
 *   TEMPERATURE 1 21.5 21.5 0
 *   LABEL 1 sensor sensor unknown
 *   RESET 1 1
 */
#include "cplus/cplus.h"
#include "stdlib/optional.hp"

int main(void) {
    optional_int ignored_retry_count = optional_int(99, nullopt);
    optional_double measured_temperature = optional_double_present(21.5);
    optional_double empty_temperature = optional_double_absent();
    optional_cstr device_label = optional_cstr_present("sensor");
    optional_cstr empty_label = optional_cstr_absent();

    println("SENTINEL", nullopt, ignored_retry_count.has_value() == nullopt,
            ignored_retry_count.value_or(7));
    println("TEMPERATURE", measured_temperature.has_value(),
            measured_temperature.value(), measured_temperature.value_or(0.0),
            empty_temperature.value_or(0.0));
    println("LABEL", device_label.has_value(), device_label.value(),
            device_label.value_or("unknown"), empty_label.value_or("unknown"));

    empty_temperature.reset();
    empty_label.reset();
    println("RESET", empty_temperature.has_value() == nullopt,
            empty_label.has_value() == nullopt);
    return 0;
}
