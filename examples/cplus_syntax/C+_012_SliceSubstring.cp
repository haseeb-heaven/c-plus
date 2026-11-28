/* C+_012_SliceSubstring.cp - ADVANCED: Slice(T)-style string_view window over
 * a checked substring taken from a stdlib string.
 * Build: c+ <file> --default --sanitize=none -o /tmp/syn
 * Expected stdout (exact): SLICE window=4 text=Beta utf8=1 refused=1
 */
#include <stdio.h>
#include "cplus/cplus.h"
#include "stdlib/string.hp"

#define Slice(ElementType) string_view

int main(void) {
    string source_text = string("prefixBetaSuffix");
    char substring_buffer[8] = {0};

    int accepted = string_substr(&source_text, 6, 4, substring_buffer,
                                 sizeof(substring_buffer));
    Slice(char) safe_window = string_view(substring_buffer, 4);
    int refused = string_substr(&source_text, 99, 4, substring_buffer,
                               sizeof(substring_buffer));

    printf("SLICE window=%zu text=%s utf8=%d refused=%d\n",
           string_view_size(&safe_window), string_view_data(&safe_window),
           string_view_is_valid_utf8(&safe_window),
           accepted == 0 && refused != 0);
    source_text.drop();
    return 0;
}
