/* C+ STL side by side: list
 *
 * C++:
 *   list<int> items{20, 30};
 *   items.push_front(10);
 *   int popped_value = items.back();
 *   items.pop();
 *
 * C+: the literal C+ template adds scope-reclaimed DataStack nodes.
 *   list<int, scope> items;
 *   items.push(20);
 *   int popped_value = items.pop();
 *
 * Expected stdout (exact):
 *   SIZE 3 MIDDLE 20
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    list<int, scope> items;
    items.push(20);
    items.push(30);
    items.push_front(10);
    int middle_value = items.at(1);
    size_t item_count = items.size();
    int popped_value = items.pop();
    println("SIZE", item_count, "MIDDLE", middle_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
