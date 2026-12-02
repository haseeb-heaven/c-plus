#include <cplus/stl.h>

int main(void) {
    map<int, int> values;
    int value = values.get(7);
    printf("unexpected value=%d\n", value);
    return 0;
}
