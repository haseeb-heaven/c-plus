/* C+ STL side by side: map
 *
 * OLD C++:
 *   std::map<int, int> scores;
 *   scores[1] = 100;
 *   int first_score = scores.at(1);
 *   scores.erase(1);
 *
 * NEW C+: the literal C+ template preserves both key and value types and adds
 * scope-reclaimed DataStack nodes. find() is the nonfatal checked lookup.
 *   std::map<int, int, scope> scores;
 *   scores.set(1, 100);
 *
 * Expected stdout (exact):
 *   SIZE 2 KEY1 100 HAS2 1
 *   AFTER_REMOVE 1 GET1_RC -1
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::map<int, int, scope> scores;
    scores.set(1, 100);
    scores.set(2, 200);
    int first_score = scores.get(1);
    int has_two = scores.contains(2);
    size_t item_count = scores.size();
    scores.erase(1);
    int missing_value = -1;
    scores.find(1, &missing_value);
    println("SIZE", item_count, "KEY1", first_score, "HAS2", has_two);
    println("AFTER_REMOVE", scores.size(), "GET1_RC", missing_value);
    return 0;
}
