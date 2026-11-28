/* Issue: saved alias before realloc must not be a false positive. */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    char **tokens = malloc(8u * sizeof(*tokens));
    char **tokens_backup;

    if (tokens == NULL) return 2;
    tokens_backup = tokens;
    tokens = realloc(tokens, 16u * sizeof(*tokens));
    if (tokens == NULL) {
        free(tokens_backup);
        return 3;
    }
    free(tokens);
    printf("SAVED_ALIAS_OK\n");
    return 0;
}
