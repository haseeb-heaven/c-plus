/* Implicit-by-reference class parameters: user syntax passes the object
 * without '&'; the callee borrows it and mutations reach the caller.
 * Primitive parameters keep C by-value semantics unless '&' is written. */
#include <stdio.h>
#include "stdlib/string.hp"

static void change_text(string text) {
    text.append("X");
}

static void change_twice(string text) {
    change_text(text);
    change_text(text);
}

static void append_both(string a, string b) {
    a.append("A");
    b.append("B");
}

static void bump_value(int n) {
    n = n + 1;
}

static void bump_ref(int *n) {
    *n = *n + 1;
}

int main(void) {
    string value = string("base");
    printf("0:%s\n", value.c_str());
    change_text(value);
    printf("1:%s\n", value.c_str());
    change_text(value);
    printf("2:%s\n", value.c_str());
    change_twice(value);
    printf("3:%s\n", value.c_str());

    string other = string("o");
    append_both(value, other);
    printf("b:%s/%s\n", value.c_str(), other.c_str());

    int n = 10;
    bump_value(n);
    printf("v:%d\n", n);
    bump_ref(&n);
    printf("r:%d\n", n);
    return 0;
}
