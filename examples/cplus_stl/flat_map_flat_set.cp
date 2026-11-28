/* C+ STL side by side: flat_map / flat_set
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::flat_map<int, int> scores{{1, 100}, {2, 200}};
 *   std::flat_set<int> unique_ids{10, 20};
 *   int first_score = scores.at(1);
 *
 * NEW C+: same type nouns and C++ method names; the memory policy is the
 * extra macro argument of the flat_map(T, U, P) / flat_set(T, P) aliases.
 *   flat_map(int, int, arena) scores;
 *   flat_map_init(int, int, arena, scores);
 *   flat_set(int, arena) unique_ids;
 *   flat_set_init(int, arena, unique_ids);
 *
 * Expected stdout (exact):
 *   MAP 2 KEY1 100
 *   SET 2 HAS10 1
 */
#include "cplus/cplus.h"
#include "stdlib/stl/flat_map.hp"
#include "stdlib/stl/flat_set.hp"

int main(void) {
    flat_map(int, int, arena) scores;
    flat_map_init(int, int, arena, scores);
    flat_map_insert(int, int, arena, scores, 1, 100);
    flat_map_insert(int, int, arena, scores, 2, 200);
    int first_score = -1;
    flat_map_get(int, int, arena, scores, 1, &first_score);

    flat_set(int, arena) unique_ids;
    flat_set_init(int, arena, unique_ids);
    flat_set_insert(int, arena, unique_ids, 10);
    flat_set_insert(int, arena, unique_ids, 20);
    int has_ten = flat_set_contains(int, arena, unique_ids, 10);

    println("MAP", flat_map_size(int, int, arena, scores), "KEY1", first_score);
    println("SET", flat_set_size(int, arena, unique_ids), "HAS10", has_ten);
    flat_map_drop(int, int, arena, scores);
    flat_set_drop(int, arena, unique_ids);
    return 0;
}
