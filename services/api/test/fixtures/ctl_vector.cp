#include <stdio.h>
#include "cplus/cplus.h"

int main(void) {
    vector<int, arena> v;
    v.push(11);
    v.push(31);
    printf("%d\n", v.size() == 2 ? v.at(0) + v.at(1) : -1);
    return 0;
}
