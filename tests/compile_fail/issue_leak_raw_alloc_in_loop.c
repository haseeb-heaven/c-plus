#include <stdlib.h>

int main(void) {
    int *p = (void *)0;
    for (int i = 0; i < 3; ++i)
        p = malloc(sizeof(int));
    return 0;
}
