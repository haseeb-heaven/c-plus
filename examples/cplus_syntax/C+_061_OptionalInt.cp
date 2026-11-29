/* C+ syntax 061: checked optional<int> equivalent.  C++ std::optional<T>
 * template syntax is NOT supported; optional_int is the concrete C+ variant.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   PRESENT 1 8080 8080
 *   MISSING 0 -1
 *   RESET 0 0
 */
#include "cplus/cplus.h"
#include "stdlib/optional.hp"

int main(void) {
    optional_int parsed_port = optional_int_present(8080);
    optional_int missing_port = optional_int_absent();

    println("PRESENT", parsed_port.has_value(), parsed_port.value(),
            parsed_port.value_or(-1));
    println("MISSING", missing_port.has_value(), missing_port.value_or(-1));

    missing_port.reset();
    println("RESET", missing_port.has_value(), missing_port.value_or(0));
    return 0;
}
