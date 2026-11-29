/* C+ null-pointer keyword: pointer initialisation. */
#include <stddef.h>
#include <stdio.h>

int main(void) {
    int *p = nullptr;
    printf("%s\n", p == NULL ? "DECL_NULLPTR_OK" : "DECL_NULLPTR_BAD");
    return p == NULL ? 0 : 1;
}
