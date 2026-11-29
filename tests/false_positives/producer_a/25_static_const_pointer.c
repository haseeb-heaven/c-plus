#include <stdio.h>
/* SAFE: a static pointer to a string literal is immutable and needs no free. */
static const char *const kMsg = "hello";
void show(void) { printf("%s\n", kMsg); }

int main(void) { return 0; }
