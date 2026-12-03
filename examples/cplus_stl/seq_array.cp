/* C+ STL extension: fixed array, old and new method names. */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/array.hp"

int main(void) {
    array cells = array(8, CPLUS_STL_STACK);
    cells.push(3);
    cells.push_back(5);
    cells.add(7);
    cells.set(0, 4);
    int first = 0, last = 0, peeked = 0;
    cells.front(&first);
    cells.back(&last);
    cells.peek(&peeked);
    println("ARR size", cells.size(), "len", cells.len(), "first", first, "last", last, "peek",
            peeked, "policy", cells.policy_id());
    println("ARR contains", cells.contains(7), "find5", cells.find(5), "empty", cells.empty(),
            "is_full", cells.is_full());
    int popped = 0;
    cells.pop(&popped);
    size_t removed = cells.remove(5);
    println("ARR popped", popped, "removed", removed, "len", cells.len());
    cells.clear();
    println("ARR cleared", cells.is_empty(), "len", cells.len());
    return 0;
}
