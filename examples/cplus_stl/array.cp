/* C+ STL side by side: array
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::array<int, 3> readings = {10, 20, 30};
 *   int middle_value = readings.at(1);
 *   size_t item_count = readings.size();
 *
 * NEW C+: the fixed-capacity array class, not a raw C array.  The only
 * added spelling is the memory-policy argument (inline STACK storage).
 *   array readings = array(3, CPLUS_STL_STACK);
 *   readings.push_back(10);
 *   int middle_value = 0; readings.at(1, &middle_value);
 *
 * Expected stdout (exact):
 *   COUNT 3 MIDDLE 20
 *   FIRST 10 LAST 30
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/array.hp"

int main(void) {
    array readings = array(3, CPLUS_STL_STACK);
    readings.push_back(10);
    readings.push_back(20);
    readings.push_back(30);
    size_t item_count = readings.len();
    int middle_value = 0;
    readings.at(1, &middle_value);
    int first_value = 0, last_value = 0;
    readings.front(&first_value);
    readings.back(&last_value);
    println("COUNT", item_count, "MIDDLE", middle_value);
    println("FIRST", first_value, "LAST", last_value);
    return 0;
}
