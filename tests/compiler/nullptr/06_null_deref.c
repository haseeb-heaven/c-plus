/* Null assignment diagnostics must survive: nullptr + dereference is unsafe. */
#include <stddef.h>

int main(void) {
    int *p = nullptr;
    *p = 7;
    return *p;
}
