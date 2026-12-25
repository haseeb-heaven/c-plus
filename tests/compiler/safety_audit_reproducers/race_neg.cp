#include <cplus/cplus.h>
#include <pthread.h>
struct counter { int value; };
static struct counter g;
static void bump(struct counter *c) { c->value++; }
CPLUS_NULLABLE static void *worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 1000; i++) bump(&g);
    return NULL;
}
int main(void) {
    pthread_t a, b;
    if (pthread_create(&a, 0, worker, 0) != 0) return 1;
    if (pthread_create(&b, 0, worker, 0) != 0) return 1;
    pthread_join(a, 0);
    pthread_join(b, 0);
    return g.value == 0;
}
