/* C+ adaptor 2/4: queue over CTL deque, bounded STACK memory policy.
 * The fixed DataStack block makes is_full() and refused pushes observable.
 */
#include "cplus/cplus.h"
#include "stdlib/stl_adaptors.hp"

int main(void) {
    stl_queue values = stl_queue(CPLUS_STL_POLICY_STACK, 6144);
    int front_value = -1, back_value = -1, peek_value = -1;
    int first_value = -1, last_value = -1, max_value = -1;
    int popped = -1, dequeued = -2, push_status = 0, after_clear = -2;
    size_t attempts = 0;

    values.push(10);
    values.enqueue(20);
    values.push(30);
    values.front(&front_value);
    values.back(&back_value);
    values.peek(&peek_value);
    values.first(&first_value);
    values.last(&last_value);
    values.max(&max_value);
    println("QUEUE size", values.size(), "front", front_value,
            "back", back_value, "empty", values.empty());
    println("QUEUE peek", peek_value, "len", values.len(),
            "first", first_value, "last", last_value, "max", max_value);

    values.pop(&popped);
    values.dequeue(&dequeued);
    println("QUEUE pop", popped, "dequeue", dequeued,
            "size", values.size());

    while (values.is_full() == 0 && attempts < 4000u) {
        values.push(50);
        attempts++;
    }
    push_status = values.push(99);
    println("QUEUE full", values.is_full(), "size", values.size(),
            "push_rc", push_status);

    values.clear();
    values.top(&after_clear);
    println("QUEUE clear empty", values.is_empty(), "size", values.len(),
            "top_rc", after_clear);
    values.drop();
    println("QUEUE dropped 1");
    return 0;
}
