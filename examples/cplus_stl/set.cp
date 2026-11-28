/* C+ STL side by side: set
 *
 * OLD C++:
 *   std::set<int> values{10, 20};
 *   values.insert(10);
 *   bool has_ten = values.count(10) != 0;
 *   values.erase(20);
 *
 * NEW C+:
 *   intset values = intset();
 *   values.insert(10);
 *   values.insert(20);
 *   values.insert(10);
 *   int has_ten = values.contains(10);
 *
 * Expected stdout (exact):
 *   SIZE 2 HAS10 1 HAS9 0
 *   AFTER_REMOVE 1 HAS20 0
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    intset values = intset();
    values.insert(10);
    values.insert(20);
    values.insert(10);
    int has_ten = values.contains(10);
    int has_nine = values.contains(9);
    size_t item_count = values.size();
    values.remove(20);
    println("SIZE", item_count, "HAS10", has_ten, "HAS9", has_nine);
    println("AFTER_REMOVE", values.size(), "HAS20", values.contains(20));
    return 0;
}
