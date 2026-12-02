/* C+ STL side by side: forward list
 *
 * C++:
 *   std::forward_list<int> items;
 *   items.push_front(30);
 *   items.push_front(10);
 *   int front_value = items.front();
 *   items.pop_front();
 *
 * C+: unified list with trailing `forward` variant and DataStack memory.
 *   list<int, data_stack, forward> items;
 *   items.push_front(30);
 *   int popped_value = items.pop_front();
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    list<int, data_stack, forward> items;
    items.push_front(30);
    items.push_front(20);
    items.push_front(10);
    int front_value = items.front();
    size_t item_count = items.size();
    int popped_value = items.pop_front();
    println("SIZE", item_count, "FRONT", front_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
