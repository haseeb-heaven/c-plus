/* C+ STL Allocator Matrix: stack<T> across default, arena, pool, datastack.
 * Expected stdout: STACK_MATRIX_OK
 */
#include "stdlib/cplus_stl/stack.hp"

int main(void) {
    stack<int> values;
    values.push(10);
    values.push(20);
    values.push(30);
    int top = values.top();
    values.pop();
    size_t count = values.size();
    if (top != 30 || count != 2u || values.top() != 20)
        return 1;
    values.clear();
    if (!values.empty())
        return 2;

    stack<int, arena> sa;
    sa.push(1);
    stack<int, pool> sp;
    sp.push(2);
    stack<int, datastack> sd;
    sd.push(3);
    if (sa.pop() != 1 || sp.pop() != 2 || sd.pop() != 3)
        return 3;

    println("STACK_MATRIX_OK");
    return 0;
}
