#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static const char *result(int fd) {
    return fd < 0 ? "denied" : "opened";
}

int main(int argc, char **argv) {
    int fd = open("/etc/passwd", O_RDONLY);
    printf("passwd=%s\n", result(fd));
    if (fd >= 0) close(fd);
    fd = open("/etc/hosts", O_RDONLY);
    printf("hosts=%s\n", result(fd));
    if (fd >= 0) close(fd);
    if (argc > 1) {
        fd = open(argv[1], O_RDONLY);
        printf("host_read=%s\n", result(fd));
        if (fd >= 0) close(fd);
        fd = open(argv[1], O_CREAT | O_WRONLY, 0600);
        printf("host_write=%s\n", result(fd));
        if (fd >= 0) close(fd);
    }
    fd = open("/work/inside.txt", O_CREAT | O_WRONLY, 0600);
    printf("workspace=%s\n", result(fd));
    if (fd >= 0) close(fd);
    return 0;
}
