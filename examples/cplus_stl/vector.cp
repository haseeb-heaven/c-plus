/* C+ STL side by side: vector
 *
 * OLD C++:
 *   std::vector<double> readings;
 *   readings.push_back(10.0);
 *   double middle_value = readings.at(1);
 *
 * NEW C+: the literal C+ template adds an arena policy while preserving the
 * element type and C++ methods. Convenience methods are additive.
 *   std::vector<double, arena> readings;
 *   readings.push_back(10.0);
 *   double middle_value = readings.at(1);
 *
 * Expected stdout (exact):
 *   COUNT 3 MIDDLE 20
 *   FRONT 10 BACK 30
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::vector<double, arena> readings;
    readings.push_back(10.0);
    readings.push_back(20.0);
    readings.push_back(30.0);
    size_t item_count = readings.size();
    double middle_value = readings.at(1);
    double front_value = readings.front();
    double back_value = readings.back();
    printf("COUNT %zu MIDDLE %.0f\n", item_count, middle_value);
    printf("FRONT %.0f BACK %.0f\n", front_value, back_value);
    return 0;
}
