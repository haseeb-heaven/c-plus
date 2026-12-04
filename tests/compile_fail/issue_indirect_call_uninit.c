typedef void (*Writer)(int *);
static void maybe_write(int *p) { (void)p; }
static Writer get_writer(void) { return maybe_write; }

int main(void) {
    int value;
    Writer fp = get_writer();
    (*fp)(&value);
    return value;
}
