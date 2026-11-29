#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::map<int, std::string<arena>> values;
    const char *value = values.get(7);
    printf("unexpected value=%s\n", value);
    return 0;
}
