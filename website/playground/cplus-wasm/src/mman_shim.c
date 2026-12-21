/* Browser WAsm memory shim: reserve/commit through calloc/free. */
#include <sys/mman.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

void *mmap(void *addr, size_t len, int prot, int flags, int fd, off_t offset) {
    (void)addr; (void)prot; (void)flags; (void)fd; (void)offset;
    if (len == 0) { errno = EINVAL; return MAP_FAILED; }
    void *p = calloc(1, len);
    if (!p) { errno = ENOMEM; return MAP_FAILED; }
    return p;
}
int munmap(void *addr, size_t len) {
    (void)len;
    if (addr && addr != MAP_FAILED) free(addr);
    return 0;
}
int mprotect(void *addr, size_t len, int prot) {
    (void)addr; (void)len; (void)prot;
    return 0;
}
int msync(void *addr, size_t len, int flags) {
    (void)addr; (void)len; (void)flags;
    return 0;
}
int madvise(void *addr, size_t len, int advice) {
    (void)addr; (void)len; (void)advice;
    return 0;
}
