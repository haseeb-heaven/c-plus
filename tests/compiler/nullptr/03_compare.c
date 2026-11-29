/* Pointer comparison against both null spellings. */
#include <stddef.h>
#include <stdio.h>

int main(void) {
    int value = 7;
    int *p = nullptr;
    if (p != nullptr) return 1;
    if (p == NULL) puts("COMPARE_NULLPTR_OK");
    p = &value;
    if (p == nullptr) return 1;
    if (p != NULL) puts("COMPARE_NONNULL_OK");
    return 0;
}
