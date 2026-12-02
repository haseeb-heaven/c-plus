/* StdLibs 006: stack<T, policy> (LIFO) and queue<T, policy> (FIFO).
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/example_006_stack_queue.cp -o /tmp/ex6 && /tmp/ex6
 */
#include "stdlib/ctl/stack.hp"
#include "stdlib/ctl/queue.hp"

int main(void) {
    stack<int, data_stack> st;
    st.push(1);
    st.push(2);
    println("Stack top={} pop={}", st.top(), st.pop());

    queue<int, data_stack> q;
    q.push(10);
    q.push(20);
    println("Queue front={} pop={}", q.front(), q.pop());
    return 0;
}
