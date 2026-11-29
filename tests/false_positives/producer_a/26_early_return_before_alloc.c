#include <stddef.h>
/* SAFE: the function returns before allocating anything, so there is nothing
   to release on that path. */
int invalid(int flag) {
    if (flag <= 0) return -1;
    return flag;
}

int main(void) { return 0; }
