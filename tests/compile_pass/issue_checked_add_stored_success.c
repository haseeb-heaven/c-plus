int checked_add(int a, int b, int *out) { *out = a + b; return 1; }
int main(void){
    int r;
    int ok = checked_add(1, 2, &r);
    int sum = 0;
    if (ok) sum = r + 1;
    return sum;
}
