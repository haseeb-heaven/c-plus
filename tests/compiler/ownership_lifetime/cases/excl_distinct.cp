#include <cplus/cplus.h>
static void both(int *a, int *b) { *a = 1; *b = 2; }
int main(void) {
    int x = 1;
    int y = 0;
    both(&x, &y);
    return x + y;
}
