/* P0.1 cross-function lifetime escape via a global object's field:
 * `gs.p = &local` leaves the field dangling once the frame returns. */
struct Holder {
    int *p;
};
static struct Holder g_holder;

int main(void) {
    int local = 2;
    g_holder.p = &local; /* [CPLUS-LIFETIME] frame-local escapes into a field */
    return 0;
}
