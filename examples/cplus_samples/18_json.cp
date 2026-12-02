#include "gs.hp"
#include <stdlib.h>
/* Inspired by the JSON sample: parse a document into one flat node pool with
 * index links, print it pretty and compact, query it, and report deep syntax
 * errors with a byte position. Original C+ code; no files are read. */
#define NODE_CAP 128
#define BYTE_CAP 2048
#define OUT_CAP 4096

enum { J_NULL, J_BOOL, J_NUM, J_STR, J_ARR, J_OBJ };

struct JNode {
    int next;
    int kind;
    int key_at;
    int key_len;
    int val_at;
    double num;
    int first;
    int count;
};

struct JParser {
    const char *text;
    size_t len;
    size_t pos;
    char err[96];
    struct JNode *nodes;
    int nn;
    char *bytes;
    int nb;
};

static char g_out[OUT_CAP];
static int g_n;

static int fail(struct JParser *p, const char *what) {
    snprintf(p->err, sizeof(p->err), "%s at byte %zu", what, p->pos);
    return -1;
}

static void skip(struct JParser *p) {
    while (p->pos < p->len) {
        char c = p->text[p->pos];
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t')
            p->pos++;
        else
            break;
    }
}

static int expect(struct JParser *p, char c) {
    char msg[48];
    skip(p);
    if (p->pos < p->len && p->text[p->pos] == c) {
        p->pos++;
        return 1;
    }
    snprintf(msg, sizeof(msg), "expected '%c'", (int)c);
    return fail(p, msg);
}

static int put_byte(struct JParser *p, char c) {
    if (p->nb >= BYTE_CAP - 1) {
        fail(p, "document too large");
        return -1;
    }
    p->bytes[p->nb++] = c;
    p->bytes[p->nb] = 0;
    return p->nb - 1;
}

static int parse_string(struct JParser *p) {
    int start = p->nb;
    if (expect(p, '"') < 0)
        return -1;
    for (;;) {
        unsigned char c;
        if (p->pos >= p->len)
            return fail(p, "unterminated string");
        c = (unsigned char)p->text[p->pos++];
        if (c == '"')
            break;
        if (c != '\\') {
            if (put_byte(p, (char)c) < 0)
                return -1;
            continue;
        }
        if (p->pos >= p->len)
            return fail(p, "bad escape");
        c = (unsigned char)p->text[p->pos++];
        if (c == 'n')
            c = '\n';
        else if (c == 't')
            c = '\t';
        else if (c == 'r')
            c = '\r';
        if (put_byte(p, (char)c) < 0)
            return -1;
    }
    put_byte(p, 0);
    return start;
}

static int new_node(struct JParser *p, int kind, int key_at, int key_len) {
    int i;
    if (p->nn >= NODE_CAP) {
        fail(p, "too many nodes");
        return -1;
    }
    i = p->nn++;
    p->nodes[i].next = -1;
    p->nodes[i].kind = kind;
    p->nodes[i].key_at = key_at;
    p->nodes[i].key_len = key_len;
    p->nodes[i].val_at = 0;
    p->nodes[i].num = 0.0;
    p->nodes[i].first = -1;
    p->nodes[i].count = 0;
    return i;
}

static int parse_value(struct JParser *p, int key_at, int key_len) {
    char c;
    int i;
    skip(p);
    if (p->pos >= p->len)
        return fail(p, "unexpected end of input");
    c = p->text[p->pos];
    if (c == '{' || c == '[') {
        int is_obj = c == '{';
        char close = is_obj ? '}' : ']';
        int first = -1;
        int last = -1;
        int count = 0;
        p->pos++;
        skip(p);
        if (p->pos >= p->len)
            return fail(p, "unclosed container");
        if (p->text[p->pos] != close) {
            for (;;) {
                int kat = 0;
                int klen = 0;
                if (is_obj) {
                    kat = parse_string(p);
                    if (kat < 0)
                        return -1;
                    klen = p->nb - 1 - kat;
                    if (expect(p, ':') < 0)
                        return -1;
                }
                i = parse_value(p, kat, klen);
                if (i < 0)
                    return -1;
                if (first < 0)
                    first = i;
                else
                    p->nodes[last].next = i;
                last = i;
                count++;
                skip(p);
                if (p->pos >= p->len)
                    return fail(p, "unclosed container");
                if (p->text[p->pos] == close)
                    break;
                if (expect(p, ',') < 0)
                    return -1;
            }
        }
        p->pos++;
        i = new_node(p, is_obj ? J_OBJ : J_ARR, key_at, key_len);
        if (i < 0)
            return -1;
        p->nodes[i].first = first;
        p->nodes[i].count = count;
        return i;
    }
    if (c == '"') {
        int at = parse_string(p);
        if (at < 0)
            return -1;
        i = new_node(p, J_STR, key_at, key_len);
        if (i >= 0)
            p->nodes[i].val_at = at;
        return i;
    }
    if (c == 't' || c == 'f' || c == 'n') {
        const char *word = c == 't' ? "true" : (c == 'f' ? "false" : "null");
        size_t n = strlen(word);
        if (p->pos + n > p->len || strncmp(p->text + p->pos, word, n) != 0)
            return fail(p, "unexpected token");
        p->pos += n;
        i = new_node(p, c == 'n' ? J_NULL : J_BOOL, key_at, key_len);
        if (i < 0)
            return -1;
        p->nodes[i].num = c == 't' ? 1.0 : 0.0;
        return i;
    }
    {
        size_t start = p->pos;
        char numtxt[64];
        char *end = (char *)0;
        while (p->pos < p->len) {
            char d = p->text[p->pos];
            if (!(isdigit((unsigned char)d) || d == '-' || d == '+' || d == '.' || d == 'e' ||
                  d == 'E'))
                break;
            p->pos++;
        }
        if (p->pos == start || p->pos - start >= sizeof(numtxt))
            return fail(p, "bad number");
        snprintf(numtxt, sizeof(numtxt), "%.*s", (int)(p->pos - start), p->text + start);
        i = new_node(p, J_NUM, key_at, key_len);
        if (i < 0)
            return -1;
        p->nodes[i].num = strtod(numtxt, &end);
        if (end == numtxt || *end != 0)
            return fail(p, "bad number");
        return i;
    }
}

static void put(const char *s) {
    while (*s != 0 && g_n + 1 < OUT_CAP)
        g_out[g_n++] = *s++;
    g_out[g_n] = 0;
}

static void put_ch(char c) {
    if (g_n + 1 < OUT_CAP) {
        g_out[g_n++] = c;
        g_out[g_n] = 0;
    }
}

static void quote(const char *s) {
    char tmp[512];
    size_t i;
    size_t n;
    snprintf(tmp, sizeof(tmp), "%s", s);
    n = strlen(tmp);
    put_ch('"');
    for (i = 0; i < n; i++) {
        char c = tmp[i];
        if (c == '"' || c == '\\') {
            put_ch('\\');
            put_ch(c);
        } else if (c == '\n')
            put("\\n");
        else if (c == '\t')
            put("\\t");
        else
            put_ch(c);
    }
    put_ch('"');
}

static void newline_indent(int indent) {
    int i;
    put_ch('\n');
    for (i = 0; i < indent; i++)
        put_ch(' ');
}

static void render(struct JParser *p, int at, int indent);

static void render_children(struct JParser *p, int first, int keyed, int indent, char open,
                            char close) {
    int c = first;
    int i = 0;
    put_ch(open);
    while (c >= 0) {
        if (i > 0)
            put_ch(',');
        if (indent >= 0)
            newline_indent(indent + 2);
        if (keyed) {
            quote(p->bytes + p->nodes[c].key_at);
            put(": ");
        }
        render(p, c, indent < 0 ? -1 : indent + 2);
        c = p->nodes[c].next;
        i++;
    }
    if (i > 0 && indent >= 0)
        newline_indent(indent);
    put_ch(close);
}

static void render(struct JParser *p, int at, int indent) {
    struct JNode *n = &p->nodes[at];
    char numstr[64];
    if (n->kind == J_NULL)
        put("null");
    else if (n->kind == J_BOOL)
        put(n->num != 0.0 ? "true" : "false");
    else if (n->kind == J_NUM) {
        snprintf(numstr, sizeof(numstr), "%.0f", n->num);
        put(numstr);
    } else if (n->kind == J_STR)
        quote(p->bytes + n->val_at);
    else if (n->kind == J_ARR)
        render_children(p, n->first, 0, indent, '[', ']');
    else
        render_children(p, n->first, 1, indent, '{', '}');
}

static int member(struct JParser *p, int at, const char *key) {
    int c = p->nodes[at].first;
    size_t n = strlen(key);
    while (c >= 0) {
        if (p->nodes[c].key_len == (int)n && strncmp(p->bytes + p->nodes[c].key_at, key, n) == 0)
            return c;
        c = p->nodes[c].next;
    }
    return -1;
}

static int element(struct JParser *p, int at, int index) {
    int c = p->nodes[at].first;
    int i = 0;
    while (c >= 0) {
        if (i == index)
            return c;
        c = p->nodes[c].next;
        i++;
    }
    return -1;
}

static int parse(struct JParser *p, const char *text) {
    int root;
    p->text = text;
    p->len = strlen(text);
    p->pos = 0;
    p->nn = 0;
    p->nb = 0;
    p->err[0] = 0;
    root = parse_value(p, 0, 0);
    if (root < 0)
        return -1;
    skip(p);
    if (p->pos != p->len)
        return fail(p, "trailing input");
    return root;
}

int main(void) {
    managed struct JNode *nodes = cplus_new_array(struct JNode, NODE_CAP);
    managed char *bytes = cplus_new_array(char, BYTE_CAP);
    struct JParser p;
    const char *doc =
        "{\"name\":\"cplus\",\"nested\":{\"depth\":2,\"list\":[10,20,30],\"flag\":true},"
        "\"authors\":[{\"name\":\"ada\",\"born\":1815},{\"name\":\"grace\",\"born\":1906}],"
        "\"nothing\":null,\"note\":\"line\\nbreak\"}";
    const char *bad[6] = {"[1, 2", "{\"a\" 1}", "[tru]", "\"abc", "{\"k\": [1, 2,]}", "1 2"};
    int root;
    int i;
    int k;
    p.nodes = nodes;
    p.bytes = bytes;
    root = parse(&p, doc);
    if (root < 0) {
        printf("json parse error: %s\n", p.err);
        return 1;
    }
    printf("json parsed %zu bytes into %d nodes\n", strlen(doc), p.nn);
    g_n = 0;
    render(&p, root, 0);
    printf("%s\n", g_out);
    g_n = 0;
    render(&p, root, -1);
    printf("json compact %d bytes\n", g_n);
    printf("%s\n", g_out);
    i = member(&p, root, "name");
    if (i >= 0) {
        g_n = 0;
        render(&p, i, -1);
        printf("json name = %s\n", g_out);
    }
    i = member(&p, root, "nested");
    if (i >= 0) {
        int depth = member(&p, i, "depth");
        int list = member(&p, i, "list");
        int third = list >= 0 ? element(&p, list, 2) : -1;
        printf("json nested.depth = %.0f\n", depth >= 0 ? p.nodes[depth].num : 0.0);
        printf("json nested.list[2] = %.0f\n", third >= 0 ? p.nodes[third].num : 0.0);
    }
    i = member(&p, root, "authors");
    if (i >= 0) {
        for (k = 0; k < 2; k++) {
            int a = element(&p, i, k);
            int nm = a >= 0 ? member(&p, a, "name") : -1;
            int born = a >= 0 ? member(&p, a, "born") : -1;
            if (nm < 0)
                continue;
            printf("json author %d: %s born %.0f\n", k, p.bytes + p.nodes[nm].val_at,
                   born >= 0 ? p.nodes[born].num : 0.0);
        }
    }
    for (i = 0; i < 6; i++) {
        if (parse(&p, bad[i]) < 0)
            printf("json '%s' -> %s\n", bad[i], p.err);
        else
            printf("json '%s' -> ok\n", bad[i]);
    }
    return 0;
}