#include <stdlib.h>
/* SAFE: the saved alias keeps ownership of the original block across a failed
   realloc, and is freed on failure while the new pointer is freed on success. */
int grow_saved(void) {
    char **tokens = malloc(8u * sizeof(*tokens));
    char **saved;
    if (tokens == NULL) return 0;
    saved = tokens;
    tokens = realloc(tokens, 16u * sizeof(*tokens));
    if (tokens == NULL) { free(saved); return 0; }
    free(tokens);
    return 1;
}

int main(void) { return 0; }
