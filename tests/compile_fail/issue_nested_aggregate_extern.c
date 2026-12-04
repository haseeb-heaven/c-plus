struct Level3 { int *ptr; };
struct Level2 { struct Level3 nested; };
struct Level1 { struct Level2 nested; };
struct Outer { struct Level1 nested; };
extern void external_mutate(struct Outer value);
int main(void) {
    int x = 10;
    struct Outer obj = { .nested.nested.nested.ptr = &x };
    external_mutate(obj);
    return x;
}
