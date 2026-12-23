int main(void) {
    volatile unsigned long x = 0;
    for (;;) {
        x = x + 1;
    }
    return 0;
}
