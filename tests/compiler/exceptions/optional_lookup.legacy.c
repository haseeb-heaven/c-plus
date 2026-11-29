#line 1 "/Users/haseeb-mir/Documents/Code/Cpp/c-plus-core/tests/compiler/exceptions/optional_lookup.cp"
#include "cplus/cplus.h"
struct maybe_int { int present; int value; };
static struct maybe_int find_value(const int *data, int count, int target) {
    struct maybe_int found;
    found.present = 0; found.value = -1;
    for (int i = 0; i < count; ++i) {
        if (data[i] == target) { found.present = 1; found.value = data[i]; break; }
    }
    return found;
}
int main(void) {
    int data[4] = {4, 8, 15, 16};
    struct maybe_int hit = find_value(data, 4, 15);
    struct maybe_int miss = find_value(data, 4, 99);
    print("present", hit.present, hit.value, miss.present, miss.value);
    return 0;
}
