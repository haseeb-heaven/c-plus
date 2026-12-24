#include <stdio.h>
#include <unistd.h>

/* Leaves a child behind after the program itself exits. Inside the PID
   namespace the child is reparented to PID 1; when that reaper exits, the
   kernel must kill it, so no process outlives the run. The argv marker lets the
   host-side test look for a survivor. */
int main(void) {
    pid_t pid = fork();
    if (pid == 0) {
        for (;;) {
            pause();
        }
        return 0;
    }
    printf("child=%s\n", pid > 0 ? "1" : "0");
    fflush(stdout);
    return 0;
}
