/* C+ STL extension: inplace vector, fixed capacity with both API spellings. */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/inplace_vector.hp"

int main(void) {
    inplace_vector fixed = inplace_vector(16, CPLUS_STL_STACK);
    fixed.push_back(10);
    fixed.push(20);
    fixed.add(20);
    fixed.insert(1, 15);
    int first = 0, last = 0, peeked = 0;
    fixed.first(&first);
    fixed.back(&last);
    fixed.peek(&peeked);
    println("IPV size", fixed.size(), "cap", fixed.capacity(), "len", fixed.len(),
            "first", first, "last", last, "peek", peeked,
            "policy", fixed.policy_id());
    println("IPV contains", fixed.contains(20), "find15", fixed.find(15),
            "is_full", fixed.is_full(), "empty", fixed.empty());
    int popped = fixed.pop_back();
    size_t removed = fixed.remove(20);
    println("IPV popped", popped, "removed", removed, "len", fixed.len());
    fixed.fill(1);
    println("IPV filled", fixed.size(), "is_full", fixed.is_full());
    fixed.clear();
    println("IPV cleared", fixed.is_empty());
    return 0;
}
