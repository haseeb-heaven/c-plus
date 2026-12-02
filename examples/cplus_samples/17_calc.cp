#include "gs.hp"
#include <math.h>
#include <stdlib.h>

/* Inspired by the calculator sample: tokenize, recursive-descent parse and
 * evaluate straight to a value, with variables and deep errors reported via
 * one status struct. Original C+ code. The expression list is embedded so
 * the transcript is deterministic; no interactive input is read. */
#define TOK_CAP 64
#define NAME_CAP 16
#define VAR_CAP 16
#define LINE_CAP 96

enum { T_NUM, T_NAME, T_OP, T_END };

struct Token {
    int kind;
    double num;
    int at;
    int len;
    char op;
};

struct Var {
    char name[NAME_CAP + 1];
    double value;
};

struct Calc {
    const char *line;
    struct Token tok[TOK_CAP];
    int ntok;
    int pos;
    struct Var vars[VAR_CAP];
    int nvars;
    char err[96];
};

static int fail(struct Calc *c, const char *msg) {
    snprintf(c->err, sizeof(c->err), "%s", msg);
    return 0;
}

static void set_var(struct Calc *c, const char *name, double value) {
    int i;
    for (i = 0; i < c->nvars; i++) {
        if (strcmp(c->vars[i].name, name) == 0) {
            c->vars[i].value = value;
            return;
        }
    }
    if (c->nvars >= VAR_CAP)
        return;
    snprintf(c->vars[c->nvars].name, NAME_CAP + 1, "%s", name);
    c->vars[c->nvars].value = value;
    c->nvars++;
}

static double get_var(struct Calc *c, const char *name, int *found) {
    int i;
    for (i = 0; i < c->nvars; i++) {
        if (strcmp(c->vars[i].name, name) == 0) {
            *found = 1;
            return c->vars[i].value;
        }
    }
    *found = 0;
    return 0.0;
}

static int tokenize(struct Calc *c) {
    size_t len = strlen(c->line);
    size_t i = 0;
    c->ntok = 0;
    c->err[0] = 0;
    while (i < len) {
        unsigned char ch = (unsigned char)c->line[i];
        if (ch == ' ' || ch == '\t') {
            i++;
            continue;
        }
        if (c->ntok >= TOK_CAP - 1)
            return fail(c, "too many tokens");
        if (isdigit(ch) || ch == '.') {
            size_t start = i;
            char text[LINE_CAP];
            char *end = (char *)0;
            double v;
            while (i < len && (isdigit((unsigned char)c->line[i]) || c->line[i] == '.'))
                i++;
            if (i - start >= LINE_CAP)
                return fail(c, "number too long");
            snprintf(text, sizeof(text), "%.*s", (int)(i - start), c->line + start);
            v = strtod(text, &end);
            if (end == text || *end != 0)
                return fail(c, "bad number");
            c->tok[c->ntok].kind = T_NUM;
            c->tok[c->ntok].num = v;
            c->tok[c->ntok].at = (int)start;
            c->tok[c->ntok].len = (int)(i - start);
            c->ntok++;
            continue;
        }
        if (isalpha(ch)) {
            size_t start = i;
            char name[NAME_CAP + 1];
            while (i < len && isalpha((unsigned char)c->line[i]))
                i++;
            if (i - start > NAME_CAP)
                return fail(c, "name too long");
            snprintf(name, sizeof(name), "%.*s", (int)(i - start), c->line + start);
            c->tok[c->ntok].kind = T_NAME;
            c->tok[c->ntok].at = (int)start;
            c->tok[c->ntok].len = (int)(i - start);
            c->ntok++;
            continue;
        }
        if (strchr("+-*/()=^", (int)ch) == (char *)0) {
            char msg[48];
            snprintf(msg, sizeof(msg), "unexpected character '%c'", (int)ch);
            return fail(c, msg);
        }
        c->tok[c->ntok].kind = T_OP;
        c->tok[c->ntok].op = (char)ch;
        c->ntok++;
        i++;
    }
    c->tok[c->ntok].kind = T_END;
    c->ntok++;
    return 1;
}

static int peek_op(struct Calc *c, char op) {
    return c->pos < c->ntok && c->tok[c->pos].kind == T_OP && c->tok[c->pos].op == op;
}

static int peek_end(struct Calc *c) {
    return c->pos < c->ntok && c->tok[c->pos].kind == T_END;
}

static void slice_name(struct Calc *c, struct Token *t, char *out, size_t cap) {
    snprintf(out, cap, "%.*s", t->len, c->line + t->at);
}

static double parse_expr(struct Calc *c);

static double parse_unary(struct Calc *c) {
    char name[NAME_CAP + 1];
    struct Token t;
    if (peek_op(c, '-')) {
        c->pos++;
        return 0.0 - parse_unary(c);
    }
    if (peek_op(c, '(')) {
        double v;
        c->pos++;
        v = parse_expr(c);
        if (c->err[0] != 0)
            return 0.0;
        if (!peek_op(c, ')')) {
            fail(c, "expected ')'");
            return 0.0;
        }
        c->pos++;
        return v;
    }
    if (c->pos >= c->ntok) {
        fail(c, "unexpected end of input");
        return 0.0;
    }
    t = c->tok[c->pos++];
    if (t.kind == T_NUM)
        return t.num;
    if (t.kind == T_NAME) {
        int found = 0;
        double v;
        slice_name(c, &t, name, sizeof(name));
        v = get_var(c, name, &found);
        if (!found) {
            char msg[64];
            snprintf(msg, sizeof(msg), "unknown variable '%s'", name);
            fail(c, msg);
            return 0.0;
        }
        return v;
    }
    if (t.kind == T_OP) {
        char msg[48];
        snprintf(msg, sizeof(msg), "unexpected '%c'", (int)t.op);
        fail(c, msg);
        return 0.0;
    }
    fail(c, "unexpected end of input");
    return 0.0;
}

static double parse_power(struct Calc *c) {
    double base = parse_unary(c);
    if (c->err[0] != 0)
        return 0.0;
    if (peek_op(c, '^')) {
        c->pos++;
        return pow(base, parse_power(c));
    }
    return base;
}

static double parse_term(struct Calc *c) {
    double v = parse_power(c);
    if (c->err[0] != 0)
        return 0.0;
    for (;;) {
        if (peek_op(c, '*')) {
            c->pos++;
            v *= parse_power(c);
        } else if (peek_op(c, '/')) {
            double d;
            c->pos++;
            d = parse_power(c);
            if (c->err[0] != 0)
                return 0.0;
            if (d == 0.0) {
                fail(c, "division by zero");
                return 0.0;
            }
            v /= d;
        } else
            break;
        if (c->err[0] != 0)
            return 0.0;
    }
    return v;
}

static double parse_expr(struct Calc *c) {
    double v = parse_term(c);
    if (c->err[0] != 0)
        return 0.0;
    for (;;) {
        if (peek_op(c, '+')) {
            c->pos++;
            v += parse_term(c);
        } else if (peek_op(c, '-')) {
            c->pos++;
            v -= parse_term(c);
        } else
            break;
        if (c->err[0] != 0)
            return 0.0;
    }
    return v;
}

static int evaluate(struct Calc *c, double *result) {
    char name[NAME_CAP + 1];
    c->pos = 0;
    c->err[0] = 0;
    if (!tokenize(c))
        return 0;
    if (c->ntok > 2 && c->tok[0].kind == T_NAME && c->tok[1].kind == T_OP && c->tok[1].op == '=') {
        double v;
        slice_name(c, &c->tok[0], name, sizeof(name));
        c->pos = 2;
        v = parse_expr(c);
        if (c->err[0] != 0)
            return 0;
        if (!peek_end(c)) {
            fail(c, "trailing input");
            return 0;
        }
        set_var(c, name, v);
        *result = v;
        return 1;
    }
    *result = parse_expr(c);
    if (c->err[0] != 0)
        return 0;
    if (!peek_end(c)) {
        fail(c, "trailing input");
        return 0;
    }
    return 1;
}

static void format_number(char *out, size_t cap, double v) {
    size_t n;
    snprintf(out, cap, "%.6f", v);
    n = strlen(out);
    while (n > 1 && out[n - 1] == '0') {
        out[--n] = 0;
    }
    if (n > 1 && out[n - 1] == '.')
        out[n - 1] = 0;
}

int main(void) {
    static struct Calc c;
    const char *lines[14] = {"1 + 2 * 3", "x = 3 * (2 + y)", "x / 4", "2 ^ 10",   "-x + 1",
                             "z = x / 3", "pi * 2",          "1 / 0", "missing",  "2 +",
                             "(1 + 2",    "3 @ 4",           "1 2",   "x = 2 * z"};
    char out[64];
    int i;
    double v;

    set_var(&c, "pi", 3.141592653589793);
    set_var(&c, "e", 2.718281828459045);
    set_var(&c, "y", 4.0);
    printf("calc expressions, name = expr, quit\n");
    for (i = 0; i < 14; i++) {
        c.line = lines[i];
        printf("calc > %s\n", c.line);
        if (evaluate(&c, &v)) {
            format_number(out, sizeof(out), v);
            printf("calc = %s\n", out);
        } else {
            printf("calc error: %s\n", c.err);
        }
    }
    printf("calc bye\n");
    return 0;
}
