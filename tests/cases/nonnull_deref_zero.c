#include <stdio.h>

static void clear_flag(int *flag) {
    *flag = 0;
}

int main(void) {
    int flag = 7;
    clear_flag(&flag);
    printf("flag=%d\n", flag);
    return 0;
}
