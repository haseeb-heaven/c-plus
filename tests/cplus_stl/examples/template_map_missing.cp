#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    map<int, int> values;
    int value = values.get(7);
    printf("unexpected value=%d\n", value);
    return 0;
}
