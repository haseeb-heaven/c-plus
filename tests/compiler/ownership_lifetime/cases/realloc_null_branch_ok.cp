#include <stdlib.h>
int main(void) {
    int *buf = malloc(8);
    if (!buf) return 1;
    int *grown = realloc(buf, 16);
    if (!grown) {
        free(buf);
        return 1;
    }
    free(grown);
    return 0;
}
