#include <stdio.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("no path\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "r");
    printf("read=%d\n", f != NULL);
    if (f != NULL) {
        fclose(f);
    }
    FILE *out = fopen("written.txt", "w");
    printf("write=%d\n", out != NULL);
    if (out != NULL) {
        fclose(out);
    }
    return 0;
}
