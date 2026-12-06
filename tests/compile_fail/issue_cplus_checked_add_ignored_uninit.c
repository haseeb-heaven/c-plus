int cplus_checked_add(int a, int b, int *out) { *out = a + b; return 1; }
int main(void){
    int r;
    cplus_checked_add(1, 2, &r);
    r + 1;
    return 0;
}
