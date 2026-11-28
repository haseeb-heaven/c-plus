/* C+ STL side by side: priority_queue
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::priority_queue<int> ranked;
 *   ranked.push(30);
 *   ranked.push(10);
 *   ranked.push(20);
 *   int top_value = ranked.top();
 *   ranked.pop();
 *
 * NEW C+: same type noun and C++ method names; the constructor gains only
 * the memory-policy argument (ARENA-backed CTL max heap).  No hand-built
 * sorted vector substitute.
 *   stl_priority_queue ranked = stl_priority_queue(CPLUS_STL_POLICY_ARENA, 8);
 *   ranked.push(30);
 *   int top_value = 0; ranked.top(&top_value);
 *
 * Expected stdout (exact):
 *   SIZE 3 TOP 30
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/stl_adaptors.hp"

int main(void) {
    stl_priority_queue ranked = stl_priority_queue(CPLUS_STL_POLICY_ARENA, 8);
    ranked.push(30);
    ranked.push(10);
    ranked.push(20);
    int top_value = 0;
    ranked.top(&top_value);
    size_t item_count = ranked.size();
    int popped_value = 0;
    ranked.pop(&popped_value);
    println("SIZE", item_count, "TOP", top_value);
    println("POPPED", popped_value, "REMAIN", ranked.size());
    return 0;
}
