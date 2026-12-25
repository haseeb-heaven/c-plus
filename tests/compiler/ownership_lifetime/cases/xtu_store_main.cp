void store_it(int *p);
int main(void) { int local = 1; store_it(&local); return local; }
