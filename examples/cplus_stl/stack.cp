/* C+ STL side by side: stack
 *
 * OLD C++:
 *   std::stack<int> pending;
 *   pending.push(10);
 *   int top_value = pending.top();
 *   pending.pop();
 *
 * NEW C+: the literal C+ template adds DataStack-backed CTL storage.
 *   std::stack<int, data_stack> pending;
 *   pending.push(10);
 *   int popped_value = pending.pop();
 *
 * Expected stdout (exact):
 *   SIZE 3 TOP 30
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::stack<int, data_stack> pending;
    pending.push(10);
    pending.push(20);
    pending.push(30);
    int top_value = pending.top();
    size_t item_count = pending.size();
    int popped_value = pending.pop();
    println("SIZE", item_count, "TOP", top_value);
    println("POPPED", popped_value, "REMAIN", pending.size());
    return 0;
}
