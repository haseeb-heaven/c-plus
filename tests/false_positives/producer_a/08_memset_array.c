#include <string.h>
/* SAFE: sizeof the destination is the exact byte count passed to memset. */
void clear_table(void) {
    int table[32];
    memset(table, 0, sizeof table);
}

int main(void) { return 0; }
