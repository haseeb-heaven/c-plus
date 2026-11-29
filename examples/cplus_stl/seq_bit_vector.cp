/* C+ STL extension: packed bit vector, old and new method names. */
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/bit_vector.hp"

int main(void) {
    bit_vector bits = bit_vector(0, CPLUS_STL_SCOPE);
    bits.push_back(1);
    bits.push(0);
    bits.add(1);
    bits.set(1, 1);
    int first = 0, last = 0, peeked = 0;
    bits.first(&first);
    bits.last(&last);
    bits.peek(&peeked);
    println("BITS size", bits.size(), "len", bits.len(), "first", first,
            "last", last, "peek", peeked, "policy", bits.policy_id());
    println("BITS contains", bits.contains(1), "find0", bits.find(0),
            "find9", bits.find(9), "empty", bits.empty(),
            "is_full", bits.is_full());
    int popped = bits.pop_back();
    size_t removed = bits.remove(1);
    println("BITS popped", popped, "removed", removed, "len", bits.len());
    bits.push_back(0);
    bits.add(0);
    bits.fill(0);
    println("BITS filled", bits.size(), "contains0", bits.contains(0));
    bits.clear();
    println("BITS cleared", bits.is_empty());
    return 0;
}
