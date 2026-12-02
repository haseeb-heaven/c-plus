/* C+ STL Allocator Matrix: queue<T> (FIFO & type::priority) across default, arena, pool, datastack.
 * Expected stdout: QUEUE_MATRIX_OK
 */
#include "stdlib/cplus_stl/queue.hp"

int main(void) {
    queue<int> fifo;
    fifo.push(10);
    fifo.push(20);
    fifo.push(30);
    int first = fifo.front();
    int popped = fifo.pop();
    if (first != 10 || popped != 10 || fifo.size() != 2u)
        return 1;
    fifo.clear();

    queue<int, type::priority> priority;
    priority.push(10);
    priority.push(30);
    priority.push(20);
    int highest = priority.top();
    int ppop = priority.pop();
    if (highest != 30 || ppop != 30 || priority.top() != 20)
        return 2;
    priority.clear();

    queue<int, arena> qa;
    qa.push(1);
    queue<int, pool> qp;
    qp.push(2);
    queue<int, datastack> qd;
    qd.push(3);
    queue<int, type::priority, arena> qpa;
    qpa.push(4);
    queue<int, type::priority, pool> qpp;
    qpp.push(5);
    queue<int, type::priority, datastack> qpd;
    qpd.push(6);

    if (qa.pop() != 1 || qp.pop() != 2 || qd.pop() != 3 || qpa.pop() != 4 || qpp.pop() != 5 ||
        qpd.pop() != 6)
        return 3;

    println("QUEUE_MATRIX_OK");
    return 0;
}
