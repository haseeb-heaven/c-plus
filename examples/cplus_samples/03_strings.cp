#include "gs.hp"
#include <stdlib.h>

/* Inspired by Goose 03_strings: byte strings, views, split/join and parsing.
 * Original C+ code; every buffer has a known capacity and writes are bounded. */
#define GS_CAP 128

struct Person {
    char name[16];
    int age;
};

static size_t trim_copy(char *dst, size_t cap, const char *src) {
    size_t a = 0;
    size_t b = strlen(src);
    size_t n;
    while (a < b && (src[a] == ' ' || src[a] == '\t'))
        a++;
    while (b > a && (src[b - 1] == ' ' || src[b - 1] == '\t'))
        b--;
    n = b - a;
    if (n >= cap)
        n = cap - 1;
    return (size_t)snprintf(dst, cap, "%.*s", (int)n, src + a);
}

/* Split on one byte into at most cap fixed-size copies. Returns the count. */
static int split_copy(char out[][32], int cap, const char *src, char sep) {
    int n = 0;
    const char *p = src;
    const char *q;
    while (n < cap) {
        q = strchr(p, sep);
        size_t len = q == (const char *)0 ? strlen(p) : (size_t)(q - p);
        if (len >= 32u)
            len = 31u;
        memcpy(out[n], p, len);
        out[n][len] = 0;
        n++;
        if (q == (const char *)0)
            break;
        p = q + 1;
    }
    return n;
}

int main(void) {
    managed char *buf = cplus_new_array(char, GS_CAP);
    char line[64];
    char body[64];
    char key[32];
    char value[32];
    char parts[8][32];
    char joined[GS_CAP];
    char upper[64];
    char word[32];
    char buf2[64];
    struct Person people[3];
    int nparts;
    int i;
    int codepoints = 0;
    const char greek[] = "αβγ";
    size_t gbytes = strlen(greek);
    size_t k;

    snprintf(buf, GS_CAP, "Hello, world! %d %.1f", 42, 2.5);
    printf("strings built '%s' (%zu bytes)\n", buf, strlen(buf));
    snprintf(buf2, sizeof(buf2), "pi=%.5f e=%.5f", 3.14159, 2.71828);
    printf("strings %s\n", buf2);

    /* Padded base conversions and fixed decimals. */
    snprintf(buf2, sizeof(buf2), "%04x %s %.3f", 255, "11111111", 2.0 / 3.0);
    printf("strings formatted %s\n", buf2);

    /* A view into text: trim, find, and two slices around the separator. */
    trim_copy(body, sizeof(body), "  key = some value  ");
    {
        char *eq = strstr(body, "=");
        size_t pos = eq == (char *)0 ? strlen(body) : (size_t)(eq - body);
        {
            char left[32];
            snprintf(left, sizeof(left), "%.*s", (int)pos, body);
            trim_copy(key, sizeof(key), left);
        }
        trim_copy(value, sizeof(value), pos < strlen(body) ? body + pos + 1 : "");
    }
    printf("strings '%s' -> '%s' / '%s'\n", body, key, value);
    printf("strings starts=%d ends=%d missing=%d\n", strncmp(body, "key", 3) == 0,
           strcmp(body + strlen(body) - 5, "value") == 0, strstr(body, "zzz") == (char *)0);

    nparts = split_copy(parts, 8, "alice,30,paris,,bob,25", ',');
    printf("strings %d parts:", nparts);
    for (i = 0; i < nparts; i++)
        printf(" '%s'", parts[i]);
    printf("\n");

    joined[0] = 0;
    for (i = 0; i < nparts; i++) {
        strncat(joined, parts[i], sizeof(joined) - strlen(joined) - 1u);
        if (i + 1 < nparts)
            strncat(joined, " | ", sizeof(joined) - strlen(joined) - 1u);
    }
    printf("strings joined %s\n", joined);

    trim_copy(word, sizeof(word), "MiXeD Case");
    for (k = 0; word[k] != 0; k++) {
        unsigned char ch = (unsigned char)word[k];
        if (isupper(ch))
            word[k] = (char)tolower(ch);
    }
    printf("strings lower %s\n", word);

    /* Parsing with a status flag: strtol reports conversion failure. */
    for (i = 0; i < nparts; i++) {
        char *end = (char *)0;
        long v = strtol(parts[i], &end, 10);
        if (end != parts[i] && *end == 0)
            printf("strings number %ld\n", v);
        else
            printf("strings text '%s'\n", parts[i]);
    }
    {
        char *end = (char *)0;
        double f = strtod("-2.5e3", &end);
        printf("strings float %.1f parsed=%d\n", f, end != (char *)0 && *end == 0);
        long h = strtol("ff", &end, 16);
        printf("strings hex %ld\n", h);
    }

    /* UTF-8 is bytes: count continuation bytes to get code points. */
    for (k = 0; k < gbytes; k++)
        if (((unsigned char)greek[k] & 0xc0u) != 0x80u)
            codepoints++;
    printf("strings utf8 %zu bytes, %d code points\n", gbytes, codepoints);

    /* Inline strings stay inside each record: no pointer per element. */
    snprintf(people[0].name, sizeof(people[0].name), "ada");
    people[0].age = 36;
    snprintf(people[1].name, sizeof(people[1].name), "grace");
    people[1].age = 45;
    snprintf(people[2].name, sizeof(people[2].name), "linus");
    people[2].age = 20;
    printf("strings people:");
    for (i = 0; i < 3; i++) {
        people[i].age++;
        printf(" %s (%d)", people[i].name, people[i].age);
    }
    printf("\n");
    return 0;
}
