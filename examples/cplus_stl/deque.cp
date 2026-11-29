/* C+ STL side by side: deque
 *
 * OLD C++ (reference only; this compiler rejects std:: and templates):
 *   std::deque<int> items;
 *   items.push_back(20);
 *   items.push_front(10);
 *   items.push_back(30);
 *   int popped_value = items.front();
 *   items.pop_front();
 *
 * NEW C+: same type noun and C++ method names; the constructor gains only
 * the memory-policy argument (ARENA-backed DataStack blocks).
 *   deque items = deque(4, CPLUS_STL_ARENA);
 *   items.push_back(20);
 *   int popped_value = items.pop_front();
 *
 * Expected stdout (exact):
 *   SIZE 3 FRONT 10 BACK 30
 *   POPPED 10 REMAIN 2
 */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/deque.hp"

int main(void) {
    deque items = deque(4, CPLUS_STL_ARENA);
    items.push_back(20);
    items.push_front(10);
    items.push_back(30);
    int front_value = 0, back_value = 0;
    items.front(&front_value);
    items.back(&back_value);
    size_t item_count = items.size();
    int popped_value = items.pop_front();
    println("SIZE", item_count, "FRONT", front_value, "BACK", back_value);
    println("POPPED", popped_value, "REMAIN", items.size());
    return 0;
}
