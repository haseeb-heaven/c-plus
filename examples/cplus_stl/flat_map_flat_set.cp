/* C+ STL side by side: flat map / flat set
 *
 * C++:
 *   std::flat_map<int, int> scores{{1, 100}, {2, 200}};
 *   std::flat_set<int> unique_ids{10, 20};
 *   int first_score = scores.at(1);
 *
 * C+: unified map/set with arena policy and `flat` variant.
 *   map<int, int, arena, type::flat> scores;
 *   set<int, arena, type::flat> unique_ids;
 *
 * Expected stdout (exact):
 *   MAP 2 KEY1 100
 *   SET 2 HAS10 1
 */
#include "stdlib/ctl/map.hp"
#include "stdlib/ctl/set.hp"

int main(void) {
    map<int, int, arena, type::flat> scores;
    scores.insert({1, 100});
    scores.insert({2, 200});
    int first_score = scores.at(1);

    set<int, arena, type::flat> unique_ids;
    unique_ids.insert(10);
    unique_ids.insert(20);
    int has_ten = unique_ids.contains(10);

    println("MAP", scores.size(), "KEY1", first_score);
    println("SET", unique_ids.size(), "HAS10", has_ten);
    return 0;
}
