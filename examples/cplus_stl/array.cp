/* C+ STL side by side: array
 *
 * OLD C++:
 *   std::array<int, 3> readings = {10, 20, 30};
 *   int middle_value = readings.at(1);
 *   size_t item_count = readings.size();
 *
 * NEW C+: (C+ uses a fixed C array for contiguous fixed-size storage)
 *   int readings[3] = {10, 20, 30};
 *   int middle_value = readings[1];
 *   size_t item_count = 3;
 *
 * Expected stdout (exact):
 *   COUNT 3 MIDDLE 20
 *   FIRST 10 LAST 30
 */
#include "cplus/cplus.h"

int main(void) {
    int readings[3] = {10, 20, 30};
    size_t item_count = 3;
    int middle_value = readings[1];
    println("COUNT", item_count, "MIDDLE", middle_value);
    println("FIRST", readings[0], "LAST", readings[item_count - 1]);
    return 0;
}
