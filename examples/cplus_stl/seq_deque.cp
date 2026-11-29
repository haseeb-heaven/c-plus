/* C+ STL extension: deque, both ends and both API spellings. */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/deque.hp"

int main(void) {
    deque window = deque(4, CPLUS_STL_ARENA);
    window.push_back(20);
    window.push_front(10);
    window.add(30);
    window.insert(1, 15);
    int first = 0, last = 0;
    window.front(&first);
    window.last(&last);
    int back_pop = window.pop_back();
    int front_pop = window.pop_front();
    println("DEQ size", window.len(), "first", first, "last", last,
            "back_pop", back_pop, "front_pop", front_pop,
            "policy", window.policy_id());
    println("DEQ contains", window.contains(15), "find30", window.find(30),
            "empty", window.is_empty(), "is_full", window.is_full());
    int peeked = 0;
    window.peek(&peeked);
    size_t removed = window.remove(15);
    println("DEQ peek", peeked, "removed", removed, "size", window.size());
    window.clear();
    println("DEQ cleared", window.empty());
    return 0;
}
