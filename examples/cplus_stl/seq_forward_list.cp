/* C+ STL extension: singly linked list, front-oriented API. */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/forward_list.hp"

int main(void) {
    forward_list chain = forward_list(0, CPLUS_STL_DATA_STACK);
    chain.push_front(20);
    chain.push(10);
    chain.add(30);
    chain.insert(1, 15);
    int first = 0, last = 0;
    chain.front(&first);
    chain.last(&last);
    println("FLIST size", chain.size(), "len", chain.len(), "first", first,
            "last", last, "policy", chain.policy_id());
    println("FLIST contains", chain.contains(15), "find30", chain.find(30),
            "empty", chain.empty(), "is_full", chain.is_full());
    int popped = 0;
    chain.pop(&popped);
    size_t removed = chain.remove(10);
    println("FLIST popped", popped, "removed", removed, "len", chain.len());
    chain.erase(0);
    println("FLIST erased", chain.size(), "front_pop", chain.pop_front());
    chain.clear();
    println("FLIST cleared", chain.is_empty());
    return 0;
}
