extern void sink(int n, ...);
void f(void) { int local = 1; sink(1, &local); }
int main(void) { f(); return 0; }
