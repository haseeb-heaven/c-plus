/* ADVERSARIAL mutation (ATOMIC-OPS): an atomic counter does not sanitise a raw global. */
#include <pthread.h>
#include <stdatomic.h>
static atomic_int c;
static int raw;
static void *worker(void *arg) { (void)arg; atomic_fetch_add(&c, 1); raw++; return 0; }
int main(void) { pthread_t a, b; pthread_create(&a, 0, worker, 0); pthread_create(&b, 0, worker, 0); pthread_join(a, 0); pthread_join(b, 0); return atomic_load(&c); }
