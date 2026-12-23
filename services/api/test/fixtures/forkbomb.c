#include <stdio.h>
#include <unistd.h>

/* A bounded fork bomb: it stops forking after a fixed number of children even if
   no limit fires, so a broken limit cannot take the host down with the test. The
   parent then waits forever, which is what gives the supervisor a chance to see
   the group and name the limit that stopped it. */
int main(void) {
    int made = 0;
    for (int i = 0; i < 200; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            for (;;) {
                pause();
            }
            return 0;
        }
        if (pid < 0) {
            break;
        }
        made++;
    }
    printf("children=%d\n", made);
    fflush(stdout);
    for (;;) {
        pause();
    }
    return 0;
}
