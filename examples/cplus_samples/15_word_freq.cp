#include "gs.hp"
#include <stdlib.h>

/* Inspired by Goose 15_word_freq. The input is an embedded original passage
 * instead of an external asset, so the port is self-contained and stable.
 * Words are slices into one buffer; no word text is duplicated. */
#define WF_CAP 128
#define WORD_CAP 32

struct Entry {
    char word[WORD_CAP];
    int count;
    size_t start;
    size_t len;
};

static int is_word_byte(unsigned char c) {
    return (c >= 'a' && c <= 'z') || c == 39;
}

static int by_count(const void *a, const void *b) {
    const struct Entry *x = (const struct Entry *)a;
    const struct Entry *y = (const struct Entry *)b;
    if (y->count != x->count)
        return (y->count > x->count) - (y->count < x->count);
    return strcmp(x->word, y->word);
}

int main(void) {
    static char text[] = "Alice was beginning to get very tired of sitting by her sister on "
                         "the bank, and of having nothing to do. Once or twice she had "
                         "peeped into the book her sister was reading, but it had no "
                         "pictures or conversations in it. Alice was curious, and she "
                         "wondered whether a cat could really grin. The cat was sitting "
                         "on a tree, and it was grinning from ear to ear. Alice asked the "
                         "cat where she should go, and the cat said that it depended on "
                         "where she wanted to be. Alice said she did not much care, and "
                         "the cat said then it did not much matter which way she went.";
    managed struct Entry *rows = cplus_new_array(struct Entry, WF_CAP);
    size_t text_len = strlen(text);
    size_t i = 0;
    int distinct = 0;
    int total = 0;
    int once = 0;
    int best = 0;
    int rc;

    for (i = 0; i < text_len; i++) {
        unsigned char c = (unsigned char)text[i];
        if (isupper(c))
            text[i] = (char)tolower(c);
    }

    i = 0;
    while (i < text_len) {
        size_t start;
        size_t len;
        int found = -1;
        int k;
        while (i < text_len && !is_word_byte((unsigned char)text[i]))
            i++;
        start = i;
        while (i < text_len && is_word_byte((unsigned char)text[i]))
            i++;
        len = i - start;
        if (len == 0)
            continue;
        if (len > WORD_CAP - 1u)
            len = WORD_CAP - 1u;
        for (k = 0; k < distinct; k++) {
            if (rows[k].len == len && memcmp(rows[k].word, text + start, len) == 0) {
                found = k;
                break;
            }
        }
        if (found < 0 && distinct < WF_CAP) {
            found = distinct++;
            snprintf(rows[found].word, WORD_CAP, "%.*s", (int)len, text + start);
            rows[found].start = start;
            rows[found].len = len;
            rows[found].count = 0;
        }
        if (found >= 0)
            rows[found].count++;
        total++;
    }

    qsort(rows, (size_t)distinct, sizeof(rows[0]), by_count);
    for (rc = 0; rc < distinct; rc++) {
        if (rows[rc].count == 1)
            once++;
        if (rows[rc].len > rows[best].len)
            best = rc;
    }
    printf("word_freq embedded: %zu bytes, %d words, %d distinct\n", text_len, total, distinct);
    printf("word_freq longest: %s\n", rows[best].word);
    printf("word_freq once: %d\n", once);
    printf("word_freq count word\n");
    for (rc = 0; rc < distinct && rc < 15; rc++)
        printf("word_freq %7d  %s\n", rows[rc].count, rows[rc].word);
    return 0;
}
