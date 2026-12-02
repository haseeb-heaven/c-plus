#include "gs.hp"
#include <stdlib.h>

/* Inspired by Goose 04_errors: three error idioms, no exceptions. Original C+. */
struct User {
    char name[16];
    int age;
};

struct Err {
    int set;
    int line;
    char msg[64];
};

static void err_clear(struct Err *e) {
    e->set = 0;
    e->line = 0;
    e->msg[0] = 0;
}

static void err_set(struct Err *e, int line, const char *msg) {
    e->set = 1;
    e->line = line;
    snprintf(e->msg, sizeof(e->msg), "%s", msg);
}

/* Idiom 1: a trailing status says whether the out parameter is meaningful. */
static int parse_age(const char *s, int *out) {
    char *end = (char *)0;
    long v;
    while (*s == ' ' || *s == '\t')
        s++;
    v = strtol(s, &end, 10);
    if (end == s || v < 0 || v > 150)
        return GS_FAIL;
    while (*end == ' ' || *end == '\t')
        end++;
    if (*end != 0)
        return GS_FAIL;
    *out = (int)v;
    return GS_OK;
}

/* Idiom 2: "found or not" is an index plus a flag, never a bogus pointer. */
static int find_user(const struct User *users, int n, const char *name, int *found) {
    int i;
    for (i = 0; i < n; i++) {
        if (strcmp(users[i].name, name) == 0) {
            *found = 1;
            return i;
        }
    }
    *found = 0;
    return -1;
}

/* Idiom 3: deep failures land in one Err owned by the caller. */
static int parse_field(const char *s, int lineno, char *out, size_t cap, struct Err *e) {
    char t[32];
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t'))
        n--;
    snprintf(t, sizeof(t), "%.*s", (int)n, s);
    n = strlen(t);
    while (n > 0 && (t[0] == ' ' || t[0] == '\t')) {
        memmove(t, t + 1, n);
        n--;
    }
    if (n == 0) {
        char msg[48];
        snprintf(msg, sizeof(msg), "line %d: empty name", lineno);
        err_set(e, lineno, msg);
        return GS_FAIL;
    }
    if (n >= cap) {
        char msg[48];
        snprintf(msg, sizeof(msg), "line %d: name too long", lineno);
        err_set(e, lineno, msg);
        return GS_FAIL;
    }
    snprintf(out, cap, "%s", t);
    return GS_OK;
}

static int parse_record(const char *line, int lineno, struct User *u, struct Err *e) {
    const char *comma = strchr(line, ',');
    char age_text[32];
    char msg[64];
    if (comma == (const char *)0) {
        snprintf(msg, sizeof(msg), "line %d: expected name,age", lineno);
        err_set(e, lineno, msg);
        return GS_FAIL;
    }
    {
        char name_field[64];
        snprintf(name_field, sizeof(name_field), "%.*s", (int)(comma - line), line);
        if (parse_field(name_field, lineno, u->name, sizeof(u->name), e) != GS_OK)
            return GS_FAIL;
    }
    snprintf(age_text, sizeof(age_text), "%.*s", (int)strlen(comma + 1), comma + 1);
    if (parse_age(age_text, &u->age) != GS_OK) {
        char trimmed[32];
        snprintf(trimmed, sizeof(trimmed), "%s", age_text);
        snprintf(msg, sizeof(msg), "line %d: bad age '%s'", lineno, trimmed);
        err_set(e, lineno, msg);
        return GS_FAIL;
    }
    return GS_OK;
}

static int load(const char *text, struct User *users, int cap, int *count, struct Err *e) {
    const char *p = text;
    int lineno = 0;
    err_clear(e);
    *count = 0;
    while (*p != 0 && *count < cap) {
        const char *q = strchr(p, '\n');
        size_t len = q == (const char *)0 ? strlen(p) : (size_t)(q - p);
        char line[64];
        lineno++;
        snprintf(line, sizeof(line), "%.*s", (int)len, p);
        if (len > 0) {
            if (parse_record(line, lineno, &users[*count], e) != GS_OK)
                return GS_FAIL;
            (*count)++;
        }
        if (q == (const char *)0)
            break;
        p = q + 1;
    }
    return GS_OK;
}

int main(void) {
    const char *values[5] = {"42", " 7 ", "-3", "abc", "200"};
    struct User users[8];
    int n = 0;
    int found = 0;
    int idx;
    int i;
    struct Err e;
    const char *cases[5] = {"ada, 36\nlinus, 20\n", "ada, 36\nlinus\n", "ada, 36\n, 20\n",
                            "ada, x\n", "averyveryverylongname, 1\n"};
    int loaded = 0;
    char line[64];

    for (i = 0; i < 5; i++) {
        int age = -1;
        int ok = parse_age(values[i], &age);
        snprintf(line, sizeof(line), "%s", values[i]);
        if (ok == GS_OK)
            printf("errors '%s' -> %d\n", line, age);
        else
            printf("errors '%s' is not an age\n", line);
    }

    snprintf(users[n].name, sizeof(users[n].name), "ada");
    users[n].age = 36;
    n++;
    snprintf(users[n].name, sizeof(users[n].name), "linus");
    users[n].age = 20;
    n++;
    idx = find_user(users, n, "linus", &found);
    if (found)
        printf("errors found %s, age %d\n", users[idx].name, users[idx].age);
    idx = find_user(users, n, "nobody", &found);
    if (!found)
        printf("errors nobody is not a user\n");
    idx = find_user(users, n, "ada", &found);
    if (found) {
        users[idx].age++;
        printf("errors ada is now %d\n", users[idx].age);
    }

    for (i = 0; i < 5; i++) {
        if (load(cases[i], users, 8, &loaded, &e) != GS_OK || e.set) {
            printf("errors error: %s\n", e.msg);
        } else {
            printf("errors loaded %d users\n", loaded);
            for (idx = 0; idx < loaded; idx++)
                printf("errors   %s %d\n", users[idx].name, users[idx].age);
        }
    }
    if (n != 2)
        return 1;
    printf("errors done\n");
    return 0;
}
