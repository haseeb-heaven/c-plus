int checked_add(int a, int b, int *out) { *out = a + b; return 1; }
int main(void){
    int r;
    int rc = checked_add(1, 2, &r);
    if (rc != 1) {
        r + 1;
    }
    return 0;
}
