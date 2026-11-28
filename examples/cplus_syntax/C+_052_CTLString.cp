/* C+ syntax 052: vendored CTL string owned by a C+ class; RAII drop()
 * releases it once.  c_text() hands a plain const char* across the C ABI
 * boundary to a C stdio function; the C layout is unchanged.
 * Build: c+ <file> --legacy-c --sanitize=none -Ithird_party/ctl -o /tmp/syn
 * Expected stdout (exact):
 *   STRING length 6 text abcdef
 *   C_ABI prefix=abc
 *   STRING dropped 1
 */
#include "cplus/cplus.h"
#include <stdio.h>
#include <ctl/string.h>

class CtlString {
    str text;
    int released;

    CtlString(const char *seed) {
        this->text = str_init(seed);
        this->released = 0;
    }

    void append(const char *suffix) { str_append(&this->text, suffix); }

    size_t length(void) { return str_size(&this->text); }

    const char *c_text(void) { return str_c_str(&this->text); }

    void drop(void) {
        if (this->released) return;
        this->released = 1;
        str_free(&this->text);
        println("STRING dropped", 1);
    }
};

static void emit_c_prefix(const char *text) {
    char prefix[4] = { text[0], text[1], text[2], '\0' };
    printf("C_ABI prefix=%s\n", prefix);
}

int main(void) {
    CtlString greeting = CtlString("abc");
    greeting.append("def");
    println("STRING length", greeting.length(), "text", greeting.c_text());
    emit_c_prefix(greeting.c_text());
    return 0;   /* CtlString.drop() runs at scope exit */
}
