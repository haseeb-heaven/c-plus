/* C+ STL side by side: queue
 *
 * OLD C++:
 *   std::queue<int> pending;
 *   pending.push(10);
 *   pending.push(20);
 *   pending.push(30);
 *   int front_value = pending.front();
 *   pending.pop();
 *
 * NEW C+:
 *   queue pending = queue();
 *   pending.push(10);
 *   pending.push(20);
 *   pending.push(30);
 *   int front_value = 0; pending.front_checked(&front_value);
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/collections.hp"

int main(void) {
    queue pending = queue();
    pending.push(10);
    pending.push(20);
    pending.push(30);
    int front_value = 0;
    pending.front_checked(&front_value);
    size_t item_count = pending.size();
    int popped_value = 0;
    pending.pop(&popped_value);
    println("SIZE", item_count, "FRONT", front_value);
    println("POPPED", popped_value, "REMAIN", pending.size());
    return 0;
}
