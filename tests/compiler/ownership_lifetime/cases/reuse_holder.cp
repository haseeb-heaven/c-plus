/* Sibling TU of the stale cross-TU handle reproducer: it keeps a raw handle
 * that outlives the allocation it came from. */
static void *saved;

void save_handle(void *p) { saved = p; }
void *load_handle(void) { return saved; }
