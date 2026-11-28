/* C+ STL side by side: map
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::map<int, int> scores;
 *   scores[1] = 100;
 *   scores[2] = 200;
 *   int first_score = scores.at(1);
 *   scores.erase(1);
 *
 * NEW C+: same type noun and C++ method names; the memory policy is the
 * extra macro argument of the map(T, U, P) alias (stdlib/stl/map.hp).
 * C+ has no operator overloading, so insert/get are the operator[] forms.
 *   map(int, int, scope) scores;
 *   map_init(int, int, scope, scores);
 *   map_insert(int, int, scope, scores, 1, 100);
 *
 * Expected stdout (exact):
 *   SIZE 2 KEY1 100 HAS2 1
 *   AFTER_REMOVE 1 GET1_RC -1
 */
#include "cplus/cplus.h"
#include "stdlib/stl/map.hp"

int main(void) {
    map(int, int, scope) scores;
    map_init(int, int, scope, scores);
    map_insert(int, int, scope, scores, 1, 100);
    map_insert(int, int, scope, scores, 2, 200);
    int first_score = -1;
    map_get(int, int, scope, scores, 1, &first_score);
    int has_two = map_contains(int, int, scope, scores, 2);
    size_t item_count = map_size(int, int, scope, scores);
    map_erase(int, int, scope, scores, 1);
    int get_missing_rc = map_find(int, int, scope, scores, 1);
    println("SIZE", item_count, "KEY1", first_score, "HAS2", has_two);
    println("AFTER_REMOVE", map_size(int, int, scope, scores), "GET1_RC",
            get_missing_rc);
    map_drop(int, int, scope, scores);
    return 0;
}
