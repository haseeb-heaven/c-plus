#include <stdio.h>
#include <sys/vfs.h>

/* A benign syscall a normal C program may use. It is allowed by the denylist
   and deliberately absent from the minimal allowlist, which is the evidence for
   the allowlist tradeoff in the threat model. */
int main(void) {
    struct statfs info;
    int rc = statfs("/", &info);
    printf("statfs=%s\n", rc == 0 ? "allowed" : "denied");
    return 0;
}
