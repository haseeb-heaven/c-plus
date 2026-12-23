/* Issue #287: the one-argument getline() extension must not shadow the C
 * library getline(char **, size_t *, FILE *).  Both forms are used in the
 * same translation unit here. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include "stdlib/ctl/string.hp"

int main(void) {
    char * CPLUS_NULLABLE line = (char * CPLUS_NULLABLE)0;
    size_t cap = 0;
    ssize_t n;
    string<arena> managed;

    n = getline(&line, &cap, stdin);
    if (n < 0) {
        free(line);
        return 1;
    }
    if (n > 0 && line[n - 1] == '\n') line[n - 1] = '\0';
    printf("posix n=%ld text=[%s]\n", (long)n, line);
    free(line);

    getline(managed);
    println("managed=[", managed.c_str(), "]");
    return 0;
}
