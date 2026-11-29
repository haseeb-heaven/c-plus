/* C+ adaptor 3/4: max priority_queue over CTL pqueue/vector, ARENA policy.
 * Scratch heap blocks are grown from the DataStack; first/last rank access
 * drains and restores the heap through the C ABI.
 */
#include "cplus/cplus.h"
#include "stdlib/stl_adaptors.hp"

int main(void) {
    stl_priority_queue values =
        stl_priority_queue(CPLUS_STL_POLICY_ARENA, 0);
    int top_value = -1, peek_value = -1, first_value = -1;
    int last_value = -1, max_value = -1, popped = -1, dequeued = -2;
    int after_clear = -2;

    values.push(10);
    values.push(40);
    values.enqueue(20);
    values.push(30);
    values.top(&top_value);
    values.peek(&peek_value);
    values.first(&first_value);
    values.last(&last_value);
    values.max(&max_value);
    println("PQUEUE size", values.size(), "top", top_value,
            "empty", values.empty(), "full", values.is_full());
    println("PQUEUE peek", peek_value, "len", values.len(),
            "first", first_value, "last", last_value, "max", max_value);

    values.pop(&popped);
    values.dequeue(&dequeued);
    println("PQUEUE pop", popped, "dequeue", dequeued,
            "size", values.size(), "is_empty", values.is_empty());

    values.clear();
    values.top(&after_clear);
    println("PQUEUE clear empty", values.empty(), "size", values.len(),
            "top_rc", after_clear);
    values.drop();
    println("PQUEUE dropped 1");
    return 0;
}
