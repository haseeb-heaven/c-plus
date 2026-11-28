/* C+ STL side by side: unordered_set
 *
 * OLD C++:
 *   std::unordered_set<int> unique_ids{7, 3};
 *   unique_ids.insert(7);
 *   bool has_seven = unique_ids.count(7) != 0;
 *   unique_ids.erase(3);
 *
 * NEW C+: (intset is an open-addressed hash set)
 *   intset unique_ids = intset();
 *   unique_ids.insert(7);
 *   unique_ids.insert(3);
 *   unique_ids.insert(7);
 *
 * Expected stdout (exact):
 *   SIZE 2 HAS7 1 HAS4 0
 *   AFTER_REMOVE 1 HAS3 0
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    intset unique_ids = intset();
    unique_ids.insert(7);
    unique_ids.insert(3);
    unique_ids.insert(7);
    int has_seven = unique_ids.contains(7);
    int has_four = unique_ids.contains(4);
    size_t item_count = unique_ids.size();
    unique_ids.remove(3);
    println("SIZE", item_count, "HAS7", has_seven, "HAS4", has_four);
    println("AFTER_REMOVE", unique_ids.size(), "HAS3", unique_ids.contains(3));
    return 0;
}
