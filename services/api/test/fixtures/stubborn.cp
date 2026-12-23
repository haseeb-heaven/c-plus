#include <signal.h>

static void ignore_term(int sig) {
    (void)sig;
}

int main(void) {
    signal(SIGTERM, ignore_term);
    for (;;) {
    }
    return 0;
}
