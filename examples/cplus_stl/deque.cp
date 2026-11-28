/* C+ STL side by side: deque
 *
 * OLD C++:
 *   std::deque<int> items;
 *   items.push_back(20);
 *   items.push_front(10);
 *   items.push_back(30);
 *   int popped_value = items.front();
 *   items.pop_front();
 *
 * NEW C+:
 *   deque items = deque();
 *   items.push_back(20);
 *   items.push_front(10);
 *   items.push_back(30);
 *   int popped_value = 0; items.pop_front(&popped_value);
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10 BACK 30
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    deque items = deque();
    items.push_back(20);
    items.push_front(10);
    items.push_back(30);
    int front_value = 0;
    int back_value = 0;
    items.at_checked(0, &front_value);
    items.at_checked(items.size() - 1, &back_value);
    size_t item_count = items.size();
    int popped_value = 0;
    items.pop_front(&popped_value);
    println("SIZE", item_count, "FRONT", front_value, "BACK", back_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
