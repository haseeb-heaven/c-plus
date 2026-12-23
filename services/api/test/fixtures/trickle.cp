#include <stdio.h>
#include <unistd.h>

int main(void) {
    for (;;) {
        printf("0123456789abcdef0123456789abcdef0123456789abcdef\n");
        fflush(stdout);
        usleep(5000);
    }
    return 0;
}
