/* ADVERSARIAL near-miss (ATOMIC-OPS): shared state is an atomic counter only. */
#include <pthread.h>
#include <stdatomic.h>
static atomic_int c;
static void *worker(void *arg) { (void)arg; atomic_fetch_add(&c, 1); return 0; }
int main(void) { pthread_t a, b; if (pthread_create(&a, 0, worker, 0) != 0) return 1; if (pthread_create(&b, 0, worker, 0) != 0) return 1; pthread_join(a, 0); pthread_join(b, 0); return atomic_load(&c); }
