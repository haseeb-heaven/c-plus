#include <stdio.h>
typedef struct Err { int code; const char *msg; } Err;
typedef struct Result { int ok; int value; } Result;
static void err_set(Err *e, int code, const char *msg) { e->code = code; e->msg = msg; }
static void err_clear(Err *e) { e->code = 0; e->msg = ""; }
static int leaf(int input, Result *out, Err *e) {
    if (input < 0) { err_set(e, 111, "negative"); out->ok = 0; out->value = -1; return -1; }
    err_clear(e);
    out->ok = 1; out->value = input * 2; return 0;
}
static int middle(int input, Result *out, Err *e) { return leaf(input, out, e); }
static int top(int input, Result *out, Err *e) { return middle(input, out, e); }
int main(void) {
    Result r; Err e;
    int rc = top(21, &r, &e);
    printf("ok %d %d %d %d\n", rc, r.ok, r.value, e.code);
    rc = top(-3, &r, &e);
    printf("bad %d %d %d %s\n", rc, r.ok, e.code, e.msg);
    return 0;
}
