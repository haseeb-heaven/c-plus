/* C+ STL side by side: flat_map / flat_set
 *
 * OLD C++:
 *   std::flat_map<int, int> scores{{1, 100}, {2, 200}};
 *   std::flat_set<int> unique_ids{10, 20};
 *   int first_score = scores.at(1);
 *
 * NEW C+: the literal C+ templates add arena policy. C+ keeps the familiar
 * names and methods while using stable node-backed CTL storage.
 *   std::flat_map<int, int, arena> scores;
 *   std::flat_set<int, arena> unique_ids;
 *
 * Expected stdout (exact):
 *   MAP 2 KEY1 100
 *   SET 2 HAS10 1
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::flat_map<int, int, arena> scores;
    scores.set(1, 100);
    scores.set(2, 200);
    int first_score = scores.get(1);

    std::flat_set<int, arena> unique_ids;
    unique_ids.insert(10);
    unique_ids.insert(20);
    int has_ten = unique_ids.contains(10);

    println("MAP", scores.size(), "KEY1", first_score);
    println("SET", unique_ids.size(), "HAS10", has_ten);
    return 0;
}
