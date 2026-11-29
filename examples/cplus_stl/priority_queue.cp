/* C+ STL side by side: priority_queue
 *
 * OLD C++:
 *   std::priority_queue<int> ranked;
 *   ranked.push(30);
 *   ranked.push(10);
 *   int top_value = ranked.top();
 *   ranked.pop();
 *
 * NEW C+: the literal C+ template adds an arena-backed CTL max heap.
 *   std::priority_queue<int, arena> ranked;
 *   ranked.push(30);
 *   int popped_value = ranked.pop();
 *
 * Expected stdout (exact):
 *   SIZE 3 TOP 30
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::priority_queue<int, arena> ranked;
    ranked.push(30);
    ranked.push(10);
    ranked.push(20);
    int top_value = ranked.top();
    size_t item_count = ranked.size();
    int popped_value = ranked.pop();
    println("SIZE", item_count, "TOP", top_value);
    println("POPPED", popped_value, "REMAIN", ranked.size());
    return 0;
}
