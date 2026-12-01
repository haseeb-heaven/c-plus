#include <signal.h>
#include <stdio.h>
#include <string.h>

static int sum_static_param(int arr[static 3]) {
    return arr[0] + arr[1] + arr[2];
}

int main(void) {
    void (*prev)(int) = signal(SIGINT, SIG_IGN);
    if (prev != SIG_ERR) {
        signal(SIGINT, prev);
    }

    int vals[3] = {10, 20, 30};
    int total = sum_static_param(vals);

    int ring[4][4] = {
        {1, 2, 3, 4},
        {5, 6, 7, 8},
        {9, 10, 11, 12},
        {13, 14, 15, 16}
    };
    memmove(ring[0], ring[1], sizeof(ring[0]) * 3u);

    printf("total=%d row0=%d row2=%d\n", total, ring[0][0], ring[2][3]);
    return 0;
}
