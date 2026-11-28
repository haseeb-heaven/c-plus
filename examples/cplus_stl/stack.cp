/* C+ STL side by side: stack
 *
 * OLD C++:
 *   std::stack<int> pending;
 *   pending.push(10);
 *   pending.push(20);
 *   pending.push(30);
 *   int top_value = pending.top();
 *   pending.pop();
 *
 * NEW C+:
 *   stack pending = stack();
 *   pending.push(10);
 *   pending.push(20);
 *   pending.push(30);
 *   int top_value = 0; pending.top_checked(&top_value);
 *
 * Expected stdout (exact):
 *   SIZE 3 TOP 30
 *   POPPED 30 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    stack pending = stack();
    pending.push(10);
    pending.push(20);
    pending.push(30);
    int top_value = 0;
    pending.top_checked(&top_value);
    size_t item_count = pending.size();
    int popped_value = 0;
    pending.pop(&popped_value);
    println("SIZE", item_count, "TOP", top_value);
    println("POPPED", popped_value, "REMAIN", pending.size());
    return 0;
}
