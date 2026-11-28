#include <stdio.h>
/* SAFE: the loop is bounded by argc, and argv[0..argc-1] are all valid. */
int main(int argc, char **argv) {
    for (int i = 0; i < argc; ++i) {
        if (argv[i] != NULL) printf("%s\n", argv[i]);
    }
    return 0;
}
