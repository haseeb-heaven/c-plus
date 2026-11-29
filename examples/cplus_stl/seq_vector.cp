/* C+ STL extension: vector, old and new method names in one class. */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/vector.hp"

int main(void) {
    vector values = vector(4, CPLUS_STL_DATA_STACK);
    values.push_back(10);
    values.push(20);
    values.add(30);
    values.insert(1, 15);
    int popped = values.pop_back();
    int head = 0, tail = 0, peeked = 0;
    values.front(&head);
    values.last(&tail);
    values.peek(&peeked);
    println("VEC size", values.size(), "len", values.len(), "popped", popped,
            "head", head, "tail", tail, "peek", peeked);
    println("VEC contains", values.contains(30), "find15", values.find(15),
            "find99", values.find(99), "empty", values.empty(),
            "is_full", values.is_full(), "policy", values.policy_id());
    values.erase(0);
    size_t removed = values.remove(30);
    int drained = 0;
    while (!values.is_empty()) {
        int item = 0;
        values.pop(&item);
        drained++;
    }
    println("VEC removed", removed, "drained", drained,
            "cleared_empty", values.empty());
    return 0;
}
