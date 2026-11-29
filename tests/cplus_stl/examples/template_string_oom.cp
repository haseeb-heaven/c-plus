#define CPLUS_STL_STRING_RESERVE 16u
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    cplus_stl_string_state *value = cplus_stl_string_create(
        arena, "this text cannot fit in the reserved string region");
    if (value != (cplus_stl_string_state*)0) {
        cplus_stl_string_release(value);
        return 1;
    }
    printf("TEMPLATE_STRING_OOM refused=1\n");
    return 0;
}
