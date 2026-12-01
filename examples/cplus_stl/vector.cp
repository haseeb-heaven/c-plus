/* C+ STL: vector
 *
 *   vector<double> readings;           // default memory
 *   vector<double, arena> readings;    // explicit memory
 *   readings.push(10.0);
 *   double middle = readings.at(1);
 *
 * Expected stdout (exact):
 *   COUNT 3 MIDDLE 20
 *   FRONT 10 BACK 30
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    vector<double> readings;
    readings.push(10.0);
    readings.push(20.0);
    readings.push(30.0);
    size_t count = readings.len();
    double middle = readings.at(1);
    double front = readings.front();
    double back = readings.back();
    printf("COUNT %zu MIDDLE %.0f\n", count, middle);
    printf("FRONT %.0f BACK %.0f\n", front, back);
    return 0;
}
