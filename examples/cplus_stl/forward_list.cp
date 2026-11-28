/* C+ STL side by side: forward_list
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::forward_list<int> items;
 *   items.push_front(30);
 *   items.push_front(20);
 *   items.push_front(10);
 *   int front_value = items.front();
 *   items.pop_front();
 *
 * NEW C+: same type noun and C++ method names; the constructor gains only
 * the memory-policy argument (DataStack storage).  No raw C array and no
 * substitution with a doubly linked list.
 *   forward_list items = forward_list(4, CPLUS_STL_DATA_STACK);
 *   items.push_front(30);
 *   int popped_value = items.pop_front();
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/forward_list.hp"

int main(void) {
    forward_list items = forward_list(4, CPLUS_STL_DATA_STACK);
    items.push_front(30);
    items.push_front(20);
    items.push_front(10);
    int front_value = 0;
    items.front(&front_value);
    size_t item_count = items.size();
    int popped_value = items.pop_front();
    println("SIZE", item_count, "FRONT", front_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
