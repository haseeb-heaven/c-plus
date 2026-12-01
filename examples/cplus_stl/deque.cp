/* C+ STL side by side: deque
 *
 * C++:
 *   deque<int> items;
 *   items.push(20);
 *   items.push_front(10);
 *   int popped_value = items.front();
 *   items.pop_front();
 *
 * C+: the literal C+ template adds arena-backed DataStack storage.
 *   deque<int, arena> items;
 *   items.push(20);
 *   int popped_value = items.pop_front();
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10 BACK 30
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    deque<int, arena> items;
    items.push(20);
    items.push_front(10);
    items.push(30);
    int front_value = items.front();
    int back_value = items.back();
    size_t item_count = items.size();
    int popped_value = items.pop_front();
    println("SIZE", item_count, "FRONT", front_value, "BACK", back_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
