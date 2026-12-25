struct S { int *p; };
static void leak(int **out) { int local = 5; struct S s; s.p = &local; *out = s.p; }
int main(void) { int d = 0; int *p = &d; leak(&p); return 0; }
