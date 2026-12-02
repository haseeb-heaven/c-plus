/* C+ STL extension: doubly linked list, both ends and both API spellings. */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/list.hp"

int main(void) {
    list items = list(0, CPLUS_STL_SCOPE);
    items.push_back(20);
    items.push_front(10);
    items.add(30);
    items.insert(1, 15);
    int first = 0, last = 0;
    items.first(&first);
    items.back(&last);
    println("LIST size", items.size(), "len", items.len(), "first", first, "last", last, "policy",
            items.policy_id());
    println("LIST contains", items.contains(15), "find30", items.find(30), "empty", items.empty(),
            "is_full", items.is_full());
    int popped = 0;
    items.pop(&popped);
    size_t removed = items.remove(10);
    println("LIST popped", popped, "removed", removed, "len", items.len());
    items.erase(0);
    println("LIST erased", items.size(), "front_pop", items.pop_front());
    items.clear();
    println("LIST cleared", items.is_empty());
    return 0;
}
