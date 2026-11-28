/* C+ STL side by side: flat_map / flat_set
 *
 * OLD C++:
 *   std::flat_map<int, int> scores{{1, 100}, {2, 200}};
 *   std::flat_set<int> unique_ids{10, 20};
 *   int first_score = scores.at(1);
 *
 * NEW C+: (intmap / intset are contiguous open-addressed flat tables)
 *   intmap scores = intmap();
 *   scores.put(1, 100);
 *   scores.put(2, 200);
 *   intset unique_ids = intset();
 *   unique_ids.insert(10);
 *
 * Expected stdout (exact):
 *   MAP 2 KEY1 100
 *   SET 2 HAS10 1
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    intmap scores = intmap();
    scores.put(1, 100);
    scores.put(2, 200);
    int first_score = 0;
    scores.get(1, &first_score);

    intset unique_ids = intset();
    unique_ids.insert(10);
    unique_ids.insert(20);
    int has_ten = unique_ids.contains(10);

    println("MAP", scores.size(), "KEY1", first_score);
    println("SET", unique_ids.size(), "HAS10", has_ten);
    return 0;
}
