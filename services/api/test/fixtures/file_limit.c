#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Writes more than the fixed 4 MiB file-size ceiling. With the default SIGXFSZ
   disposition the kernel kills the program; the run must report
   RESOURCE_EXCEEDED/file_size rather than an ordinary exit. */
int main(void) {
    int fd = open("/work/big.bin", O_CREAT | O_WRONLY | O_TRUNC, 0600);
    if (fd < 0) {
        printf("open=denied\n");
        return 0;
    }
    char chunk[65536];
    memset(chunk, 'x', sizeof(chunk));
    for (int i = 0; i < 100; i++) {
        if (write(fd, chunk, sizeof(chunk)) != (ssize_t)sizeof(chunk)) {
            printf("write=stopped at %d\n", i);
            close(fd);
            return 0;
        }
    }
    printf("write=complete\n");
    close(fd);
    return 0;
}
