/* C+ STL side by side: list
 *
 * OLD C++:
 *   std::list<int> items{20, 30};
 *   items.push_front(10);
 *   int middle_value = *std::next(items.begin());
 *   int popped_value = items.back();
 *   items.pop_back();
 *
 * NEW C+:
 *   list items = list();
 *   items.push_back(20);
 *   items.push_back(30);
 *   items.push_front(10);
 *   int middle_value = 0; items.at_checked(1, &middle_value);
 *
 * Expected stdout (exact):
 *   SIZE 3 MIDDLE 20
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    list items = list();
    items.push_back(20);
    items.push_back(30);
    items.push_front(10);
    int middle_value = 0;
    items.at_checked(1, &middle_value);
    size_t item_count = items.size();
    int popped_value = 0;
    items.pop_back(&popped_value);
    println("SIZE", item_count, "MIDDLE", middle_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
