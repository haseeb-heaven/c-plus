/* C+ STL side by side: forward_list
 *
 * OLD C++:
 *   std::forward_list<int> items;
 *   items.push_front(30);
 *   items.push_front(20);
 *   items.push_front(10);
 *   int front_value = items.front();
 *   items.pop_front();
 *
 * NEW C+: (C+ uses list with front-only operations for singly linked storage)
 *   list items = list();
 *   items.push_front(30);
 *   items.push_front(20);
 *   items.push_front(10);
 *   int front_value = 0; items.at_checked(0, &front_value);
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    list items = list();
    items.push_front(30);
    items.push_front(20);
    items.push_front(10);
    int front_value = 0;
    items.at_checked(0, &front_value);
    size_t item_count = items.size();
    int popped_value = 0;
    items.pop_front(&popped_value);
    println("SIZE", item_count, "FRONT", front_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
