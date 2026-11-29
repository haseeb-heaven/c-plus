#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::forward_list<int, arena> values;
    values.push(1);
    values.push(3);
    values.insert(1, 2);
    int ok = values.len() == 3u && values.get(0) == 3 && values.get(1) == 2 &&
             values.get(2) == 1 && values.front() == 3 && values.back() == 1 &&
             values.erase(1) == 0 && values.remove(3) == 1 &&
             values.pop() == 1 && values.is_empty();
    printf("FORWARD %d\n", ok);
    return 0;
}
