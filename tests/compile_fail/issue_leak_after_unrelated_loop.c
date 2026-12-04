#include <stdlib.h>

int main(void) {
    for (int i = 0; i < 1; ++i) {
    }
    int *p = malloc(sizeof(int));
    if (!p) return 1;
    return 0;
}
