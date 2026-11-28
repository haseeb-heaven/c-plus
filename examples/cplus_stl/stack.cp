/* C+ STL side by side: stack
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::stack<int> pending;
 *   pending.push(10);
 *   pending.push(20);
 *   pending.push(30);
 *   int top_value = pending.top();
 *   pending.pop();
 *
 * NEW C+: same type noun and C++ method names; the constructor gains only
 * the memory-policy argument (DataStack-backed CTL stack).
 *   stl_stack pending = stl_stack(CPLUS_STL_POLICY_DATA_STACK, 8);
 *   pending.push(10);
 *   int top_value = 0; pending.top(&top_value);
 *
 * Expected stdout (exact):
 *   SIZE 3 TOP 30
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/stl_adaptors.hp"

int main(void) {
    stl_stack pending = stl_stack(CPLUS_STL_POLICY_DATA_STACK, 8);
    pending.push(10);
    pending.push(20);
    pending.push(30);
    int top_value = 0;
    pending.top(&top_value);
    size_t item_count = pending.size();
    int popped_value = 0;
    pending.pop(&popped_value);
    println("SIZE", item_count, "TOP", top_value);
    println("POPPED", popped_value, "REMAIN", pending.size());
    return 0;
}
