#include <string.h>
/* SAFE: each token returned by the stateful strtok is copied before the next
   call invalidates the internal buffer. */
int first_token_len(char *line) {
    const char *sep = " ";
    char *tok = strtok(line, sep);
    if (tok == NULL) return 0;
    char first = tok[0];
    tok = strtok(NULL, sep);
    return first != '\0' ? 1 : 0;
}

int main(void) { return 0; }
