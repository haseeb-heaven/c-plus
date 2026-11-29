#include <stdio.h>
/* SAFE: the C standard guarantees argv[argc] is NULL, so this loop has a
   proven sentinel and cannot walk past the argument vector. */
int main(int argc, char **argv) {
    (void)argc;
    for (int i = 0; argv[i] != NULL; ++i) {
        if (argv[i][0] == '-') printf("option\n");
    }
    return 0;
}
