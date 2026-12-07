/* P0.1 cross-function lifetime escape: storing the address of an automatic
 * local into a global pointer leaves the global dangling once the frame
 * returns.  The compiler must reject it. */
static int *g_slot;

int main(void) {
    int local = 1;
    g_slot = &local; /* [CPLUS-LIFETIME] address of a frame-local escapes */
    return 0;
}
