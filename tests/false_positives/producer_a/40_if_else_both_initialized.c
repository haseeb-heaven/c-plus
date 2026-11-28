#include <stddef.h>
/* SAFE: both branches initialize x before it is read; no pointer is involved. */
int pick(int flag) {
    int x;
    if (flag) x = 1; else x = 2;
    return x;
}

int main(void) { return 0; }
