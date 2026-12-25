extern void reg(void (*cb)(void *), void *ctx);
static void cb(void *p) { *(int *)p = 2; }
void f(void) { int local = 1; reg(cb, &local); }
int main(void) { f(); return 0; }
