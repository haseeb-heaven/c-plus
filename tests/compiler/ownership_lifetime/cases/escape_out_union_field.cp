union U { int *p; long i; };
static void leak(int **out) { int local = 5; union U u; u.p = &local; *out = u.p; }
int main(void) { int d = 0; int *p = &d; leak(&p); return 0; }
