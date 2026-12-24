#include <stdlib.h>
int main(void) {
    int *p = malloc(sizeof(int));
    for (int i = 0; i < 2; i++)
        free(p);
    return 0;
}
