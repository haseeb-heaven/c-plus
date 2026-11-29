/* Exact probe from the nullptr keyword task: must build and run. */
#include <stddef.h>

int main(void) {
    int *pointer = nullptr;
    if (pointer == NULL) return 0;
    return 1;
}
