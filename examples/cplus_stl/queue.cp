/* C+ STL side by side: queue
 *
 * OLD C++:
 *   std::queue<int> pending;
 *   pending.push(10);
 *   int front_value = pending.front();
 *   pending.pop();
 *
 * NEW C+: the literal C+ template adds DataStack-backed CTL storage.
 *   std::queue<int, data_stack> pending;
 *   pending.push(10);
 *   int popped_value = pending.pop();
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::queue<int, data_stack> pending;
    pending.push(10);
    pending.push(20);
    pending.push(30);
    int front_value = pending.front();
    size_t item_count = pending.size();
    int popped_value = pending.pop();
    println("SIZE", item_count, "FRONT", front_value);
    println("POPPED", popped_value, "REMAIN", pending.size());
    return 0;
}
