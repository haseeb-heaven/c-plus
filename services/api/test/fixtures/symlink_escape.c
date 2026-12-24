#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

static void probe(const char *path, const char *label) {
    int fd = open(path, O_RDONLY);
    printf("%s=%s\n", label, fd < 0 ? "denied" : "opened");
    if (fd >= 0) close(fd);
}

int main(int argc, char **argv) {
    unlink("/work/link");
    if (symlink("/etc/passwd", "/work/link") == 0) {
        probe("/work/link", "symlink_etc");
    } else {
        printf("symlink_etc=denied\n");
    }
    probe("/work/../../../../../../etc/passwd", "traversal");
    probe("/proc/1/root/etc/passwd", "proc_root");
    if (argc > 1) {
        unlink("/work/hostlink");
        if (symlink(argv[1], "/work/hostlink") == 0) {
            probe("/work/hostlink", "symlink_host");
        } else {
            printf("symlink_host=denied\n");
        }
    }
    return 0;
}
