/* C+ syntax 059: stdlib vector used like vector<int>, without any manual
 * allocation in user code.  Growth is handled internally by the class.
 * Build: c+ <file> --default --no-werror --sanitize=none -I. -o /tmp/syn
 * Expected stdout (exact):
 *   COUNT 3 MIDDLE 20
 *   ITEM 0 10
 *   ITEM 1 20
 *   ITEM 2 30
 *   SUM 60
 */
#include "cplus/cplus.h"
#include "stdlib/vector.hp"

int main(void) {
    vector numbers = vector();
    numbers.push_back(10);
    numbers.push_back(20);
    numbers.push_back(30);

    size_t item_count = numbers.size();
    int middle_value = numbers.at(1);
    println("COUNT", item_count, "MIDDLE", middle_value);

    int running_sum = 0;
    for (size_t index = 0; index < numbers.size(); index++) {
        int item_value = numbers.at(index);
        println("ITEM", index, item_value);
        running_sum += item_value;
    }
    println("SUM", running_sum);
    return 0;
}
