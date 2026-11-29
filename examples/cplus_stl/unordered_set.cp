/* C+ STL side by side: unordered_set
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::unordered_set<int> unique_ids{7, 3};
 *   unique_ids.insert(7);
 *   bool has_seven = unique_ids.count(7) != 0;
 *   unique_ids.erase(3);
 *
 * NEW C+: same type noun and C++ method names; the memory policy is the
 * extra macro argument of the unordered_set(T, P) alias.
 *   unordered_set(int, arena) unique_ids;
 *   unordered_set_init(int, arena, unique_ids);
 *   unordered_set_insert(int, arena, unique_ids, 7);
 *
 * Expected stdout (exact):
 *   SIZE 2 HAS7 1 HAS4 0
 *   AFTER_REMOVE 1 HAS3 0
 */
#include "cplus/cplus.h"
#include "stdlib/stl/unordered_set.hp"

int main(void) {
    unordered_set(int, arena) unique_ids;
    unordered_set_init(int, arena, unique_ids);
    unordered_set_insert(int, arena, unique_ids, 7);
    unordered_set_insert(int, arena, unique_ids, 3);
    unordered_set_insert(int, arena, unique_ids, 7);
    int has_seven = unordered_set_contains(int, arena, unique_ids, 7);
    int has_four = unordered_set_contains(int, arena, unique_ids, 4);
    size_t item_count = unordered_set_size(int, arena, unique_ids);
    unordered_set_erase(int, arena, unique_ids, 3);
    println("SIZE", item_count, "HAS7", has_seven, "HAS4", has_four);
    println("AFTER_REMOVE", unordered_set_size(int, arena, unique_ids), "HAS3",
            unordered_set_contains(int, arena, unique_ids, 3));
    unordered_set_drop(int, arena, unique_ids);
    return 0;
}
