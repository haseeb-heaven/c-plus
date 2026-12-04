struct Wrap { int *items[2]; };
extern void external_take(struct Wrap w);
int main(void) {
    int x = 1;
    int y = 2;
    struct Wrap w;
    w.items[0] = &x;
    w.items[1] = &y;
    external_take(w);
    return x;
}
