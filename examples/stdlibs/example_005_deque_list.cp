/* StdLibs 005: deque<T, policy> and doubly-linked list<T, policy>.
 *
 * Build & run (from repo root):
 *   ./build/c+ examples/stdlibs/example_005_deque_list.cp -o /tmp/ex5 && /tmp/ex5
 */
#include "stdlib/ctl/deque.hp"
#include "stdlib/ctl/list.hp"

int main(void) {
    deque<int, arena> dq;
    dq.push_back(20);
    dq.push_front(10);
    dq.push_back(30);
    int df = dq.front();
    int db = dq.back();
    println("Deque: {} (front={}, back={})", dq, df, db);

    list<int, pool> lst;
    lst.push_back(100);
    lst.push_front(50);
    println("List len={} front={} back={}", lst.length(), lst.front(), lst.back());
    return 0;
}
