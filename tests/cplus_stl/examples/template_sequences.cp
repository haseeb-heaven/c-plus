#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::array<int, 4, arena> fixed;
    fixed.fill(7);
    fixed.set(2, 9);
    int fixed_ok = fixed.len() == 4u && fixed.get(2) == 9 && fixed.is_full();
    fixed.clear();
    int fixed_clear_ok = fixed.len() == 4u && fixed.get(0) == 0 && fixed.get(3) == 0;
    fixed_ok = fixed_ok && fixed_clear_ok;

    std::deque<double, data_stack> deque;
    deque.push_back(1.5);
    deque.push_front(2.5);
    deque.insert(1, 3.5);
    double deque_middle = deque.get(1);
    int deque_ok = deque.len() == 3u && deque_middle == 3.5 &&
                   deque.erase(0) == 0 && deque.first() == 3.5 &&
                   deque.remove_front() == 1 && deque.remove_back() == 1 && deque.is_empty();

    std::list<int, scope> list;
    list.push_back(1);
    list.push_back(2);
    list.insert(1, 7);
    int list_ok = list.len() == 3u && list.get(1) == 7 &&
                  list.remove(7) == 1 && list.last() == 2 &&
                  list.remove_front() == 1 && list.remove_back() == 1 && list.is_empty();

    std::inplace_vector<int, 2, stack> inplace;
    inplace.push(1);
    inplace.push(2);
    int inplace_refused = inplace.push(3);
    int inplace_ok = inplace_refused == -1 && inplace.is_full() &&
                     inplace.pop() == 2;

    std::stack<int, arena> stack;
    stack.push(1);
    stack.push(2);
    int stack_ok = stack.top() == 2 && stack.pop() == 2 && stack.peek() == 1 && stack.len() == 1u;

    std::queue<int, data_stack> queue;
    queue.push(1);
    queue.push(2);
    int queue_ok = queue.pop() == 1 && queue.front() == 2 && queue.len() == 1u &&
                   queue.enqueue(3) == 0 && queue.dequeue() == 2 && queue.dequeue() == 3 && queue.is_empty();

    std::priority_queue<int, scope> priority;
    priority.push(1);
    priority.push(3);
    priority.push(2);
    int priority_first = priority.max();
    int priority_next = priority.pop();
    int priority_ok = priority_first == 3 && priority_next == 3 && priority.top() == 2;

    std::hive<int, arena> hive;
    hive.push(5);
    hive.push(6);
    int hive_ok = hive.contains(5) && hive.pop() == 5 && hive.len() == 1u;

    printf("TEMPLATE_SEQUENCES fixed=%d deque=%d list=%d inplace=%d stack=%d queue=%d priority=%d hive=%d\n",
           fixed_ok, deque_ok, list_ok, inplace_ok, stack_ok, queue_ok,
           priority_ok, hive_ok);
    return 0;
}
