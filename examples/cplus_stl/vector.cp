/* C+ STL side by side: vector
 *
 * OLD C++:
 *   std::vector<int> readings;
 *   readings.push_back(10);
 *   readings.push_back(20);
 *   readings.push_back(30);
 *   int middle_value = readings.at(1);
 *
 * NEW C+:
 *   vector readings = vector();
 *   readings.push_back(10);
 *   readings.push_back(20);
 *   readings.push_back(30);
 *   int middle_value = readings.at(1);
 *
 * Expected stdout (exact):
 *   COUNT 3 MIDDLE 20
 *   FRONT 10 BACK 30
 */
#include "cplus/cplus.h"
#include "stdlib/vector.hp"

int main(void) {
    vector readings = vector();
    readings.push_back(10);
    readings.push_back(20);
    readings.push_back(30);
    size_t item_count = readings.size();
    int middle_value = readings.at(1);
    println("COUNT", item_count, "MIDDLE", middle_value);
    println("FRONT", readings.at(0), "BACK", readings.at(item_count - 1));
    return 0;
}
