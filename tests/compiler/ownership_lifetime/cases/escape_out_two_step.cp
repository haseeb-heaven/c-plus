static void leak(int **out) { int local = 5; int *q = &local; int *r = q; *out = r; }
int main(void) { int d = 0; int *p = &d; leak(&p); return 0; }
