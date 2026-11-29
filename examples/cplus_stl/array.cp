/* C+ STL side by side: array
 *
 * OLD C++:
 *   std::array<int, 3> readings = {10, 20, 30};
 *   int middle_value = readings.at(1);
 *
 * NEW C+: the fixed capacity keeps std::array<T, N> syntax; the optional
 * third policy argument is an additive C+ extension.
 *   std::array<int, 3, stack> readings;
 *   readings.set(0, 10);
 *
 * Expected stdout (exact):
 *   COUNT 3 MIDDLE 20
 *   FIRST 10 LAST 30
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::array<int, 3, stack> readings;
    readings.set(0, 10);
    readings.set(1, 20);
    readings.set(2, 30);
    size_t item_count = readings.len();
    int middle_value = readings.at(1);
    int first_value = readings.front();
    int last_value = readings.back();
    println("COUNT", item_count, "MIDDLE", middle_value);
    println("FIRST", first_value, "LAST", last_value);
    return 0;
}
