/* C+ STL side by side: queue
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::queue<int> pending;
 *   pending.push(10);
 *   pending.push(20);
 *   pending.push(30);
 *   int front_value = pending.front();
 *   pending.pop();
 *
 * NEW C+: same type noun and C++ method names; the constructor gains only
 * the memory-policy argument (DataStack-backed CTL queue).
 *   stl_queue pending = stl_queue(CPLUS_STL_POLICY_DATA_STACK, 8);
 *   pending.push(10);
 *   int front_value = 0; pending.front(&front_value);
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/stl_adaptors.hp"

int main(void) {
    stl_queue pending = stl_queue(CPLUS_STL_POLICY_DATA_STACK, 8);
    pending.push(10);
    pending.push(20);
    pending.push(30);
    int front_value = 0;
    pending.front(&front_value);
    size_t item_count = pending.size();
    int popped_value = 0;
    pending.pop(&popped_value);
    println("SIZE", item_count, "FRONT", front_value);
    println("POPPED", popped_value, "REMAIN", pending.size());
    return 0;
}
