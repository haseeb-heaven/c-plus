#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/sysmacros.h>
#include <unistd.h>

static void show(const char *label, long rc) {
    printf("%s=%s\n", label, rc < 0 ? "denied" : "opened");
}

int main(void) {
    unsigned long flags = CLONE_NEWUSER | CLONE_NEWNS | CLONE_NEWNET | CLONE_NEWPID | CLONE_NEWIPC | CLONE_NEWUTS;
    show("clone_ns", syscall(SYS_clone, flags | SIGCHLD, 0, 0, 0, 0));
#ifdef SYS_clone3
    {
        unsigned long long args[11];
        memset(args, 0, sizeof(args));
        errno = 0;
        long rc = syscall(SYS_clone3, args, sizeof(args));
        printf("clone3=%s\n", rc < 0 && errno == ENOSYS ? "enosys" : (rc < 0 ? "denied" : "opened"));
    }
#endif
#ifdef SYS_open_tree
    show("open_tree", syscall(SYS_open_tree, AT_FDCWD, "/", 0));
#endif
#ifdef SYS_mount_setattr
    show("mount_setattr", syscall(SYS_mount_setattr, AT_FDCWD, "/", 0, NULL, 0));
#endif
    show("mknod", mknod("/work/node", S_IFCHR | 0600, makedev(1, 3)));
    int lib = open("/lib/cplus-sandbox-write-test", O_CREAT | O_WRONLY, 0600);
    show("lib_write", lib < 0 ? -1 : 0);
    if (lib >= 0) close(lib);
    int proc = open("/proc/self/status", O_RDONLY);
    show("proc_status", proc < 0 ? -1 : 0);
    if (proc >= 0) close(proc);
    int host_bin = open("/bin/sh", O_RDONLY);
    show("host_bin", host_bin < 0 ? -1 : 0);
    if (host_bin >= 0) close(host_bin);
    return 0;
}
