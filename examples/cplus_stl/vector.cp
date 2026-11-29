/* C+ STL side by side: vector
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::vector<int> readings;
 *   readings.push_back(10);
 *   readings.push_back(20);
 *   readings.push_back(30);
 *   int middle_value = readings.at(1);
 *
 * NEW C+: same type noun and C++ method names.  The only added spelling is
 * the memory-policy argument of the constructor (DataStack storage).
 *   vector readings = vector(4, CPLUS_STL_DATA_STACK);
 *   readings.push_back(10);
 *   int middle_value = 0; readings.at(1, &middle_value);
 *
 * Expected stdout (exact):
 *   COUNT 3 MIDDLE 20
 *   FRONT 10 BACK 30
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/vector.hp"

int main(void) {
    vector readings = vector(4, CPLUS_STL_DATA_STACK);
    readings.push_back(10);
    readings.push_back(20);
    readings.push_back(30);
    size_t item_count = readings.size();
    int middle_value = 0;
    readings.at(1, &middle_value);
    int front_value = 0, back_value = 0;
    readings.front(&front_value);
    readings.back(&back_value);
    println("COUNT", item_count, "MIDDLE", middle_value);
    println("FRONT", front_value, "BACK", back_value);
    return 0;
}
