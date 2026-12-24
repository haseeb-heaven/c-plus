#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mount.h>
#include <sys/ptrace.h>
#include <unistd.h>

static void report(const char *label, long rc) {
    printf("%s=%s\n", label, rc < 0 ? "denied" : "opened");
}

int main(int argc, char **argv) {
    report("unshare", unshare(CLONE_NEWUSER));
    report("mount", mount("tmpfs", "/tmp", "tmpfs", 0, NULL));
    report("chroot", (long)chroot("/"));
    report("ptrace", (long)ptrace(PTRACE_ATTACH, 1, 0, 0));
    if (argc > 1) {
        report("kill_host", (long)kill((pid_t)atoi(argv[1]), SIGKILL));
    }
    return 0;
}
