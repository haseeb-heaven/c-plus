/* C+ adaptor 1/4: stack over CTL deque, DATA_STACK memory policy.
 * C++ surface: push/top/pop/empty/size.  C+ aliases: peek/len/is_empty/
 * is_full/enqueue/dequeue/max/first/last/clear.  No heap, no new syntax.
 * Build: c+ <file> --default --sanitize=none -I. -Ithird_party/ctl \
 *            adaptor_shim.o adaptor_shim_ops.o
 */
#include "cplus/cplus.h"
#include "stdlib/stl_adaptors.hp"

int main(void) {
    stl_stack values = stl_stack(CPLUS_STL_POLICY_DATA_STACK, 0);
    int top_value = -1, peek_value = -1, first_value = -1;
    int last_value = -1, max_value = -1, popped = -1, dequeued = -2;
    int after_clear = -2;

    values.push(10);
    values.push(20);
    values.enqueue(30);
    values.top(&top_value);
    values.peek(&peek_value);
    values.first(&first_value);
    values.last(&last_value);
    values.max(&max_value);
    println("STACK size", values.size(), "top", top_value,
            "empty", values.empty(), "full", values.is_full());
    println("STACK peek", peek_value, "len", values.len(),
            "first", first_value, "last", last_value, "max", max_value);

    values.pop(&popped);
    values.push(40);
    values.dequeue(&dequeued);
    println("STACK pop", popped, "dequeue", dequeued,
            "size", values.size(), "is_empty", values.is_empty());

    values.clear();
    values.top(&after_clear);
    println("STACK clear empty", values.empty(), "size", values.len(),
            "top_rc", after_clear);
    values.drop();
    println("STACK dropped 1");
    return 0;
}
