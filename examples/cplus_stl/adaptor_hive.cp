/* C+ adaptor 4/4: hive over CTL hive, SCOPE memory policy.
 * The container records the DataStack bump mark at construction and rewinds
 * it once in drop().  Stable element addresses and slot reuse are CTL's.
 */
#include "cplus/cplus.h"
#include "stdlib/stl_adaptors.hp"

int main(void) {
    stl_hive values = stl_hive(CPLUS_STL_POLICY_SCOPE, 0);
    int first_value = -1, last_value = -1, max_value = -1, peek_value = -1;
    int found_before = -1, erased = -1, found_after = -1;
    int popped = -1, dequeued = -2, after_clear = -2;

    values.insert(11);
    values.push(33);
    values.enqueue(22);
    values.first(&first_value);
    values.last(&last_value);
    values.max(&max_value);
    values.peek(&peek_value);
    found_before = values.contains(22);
    erased = values.erase(22);
    found_after = values.contains(22);
    println("HIVE size", values.size(), "first", first_value,
            "last", last_value, "max", max_value);
    println("HIVE peek", peek_value, "len", values.len(),
            "empty", values.empty(), "full", values.is_full());
    println("HIVE contains", found_before, "erase", erased,
            "contains_after", found_after);

    values.dequeue(&dequeued);
    values.pop(&popped);
    println("HIVE dequeue", dequeued, "pop", popped,
            "size", values.size(), "is_empty", values.is_empty());

    values.clear();
    values.top(&after_clear);
    println("HIVE clear empty", values.empty(), "size", values.len(),
            "top_rc", after_clear);
    values.drop();
    println("HIVE dropped 1");
    return 0;
}
