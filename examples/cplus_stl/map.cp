/* C+ STL side by side: map
 *
 * OLD C++:
 *   std::map<int, int> scores;
 *   scores[1] = 100;
 *   scores[2] = 200;
 *   int first_score = scores.at(1);
 *   scores.erase(1);
 *
 * NEW C+:
 *   intmap scores = intmap();
 *   scores.put(1, 100);
 *   scores.put(2, 200);
 *   int first_score = 0; scores.get(1, &first_score);
 *
 * Expected stdout (exact):
 *   SIZE 2 KEY1 100 HAS2 1
 *   AFTER_REMOVE 1 GET1_RC -1
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    intmap scores = intmap();
    scores.put(1, 100);
    scores.put(2, 200);
    int first_score = 0;
    scores.get(1, &first_score);
    int has_two = scores.contains(2);
    size_t item_count = scores.size();
    scores.remove(1);
    int get_missing_rc = scores.get(1, &first_score);
    println("SIZE", item_count, "KEY1", first_score, "HAS2", has_two);
    println("AFTER_REMOVE", scores.size(), "GET1_RC", get_missing_rc);
    return 0;
}
