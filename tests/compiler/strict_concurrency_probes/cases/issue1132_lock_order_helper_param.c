#include <pthread.h>

static pthread_mutex_t ma = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mb = PTHREAD_MUTEX_INITIALIZER;

static void lock_it(pthread_mutex_t *p) {
    pthread_mutex_lock(p);
    pthread_mutex_unlock(p);
}
static void first(void) {
    pthread_mutex_lock(&ma);
    lock_it(&mb);
    pthread_mutex_unlock(&ma);
}
static void other(void) {
    pthread_mutex_lock(&mb);
    lock_it(&ma);
    pthread_mutex_unlock(&mb);
}
static void *w1(void *arg) { (void)arg; first(); return 0; }
static void *w2(void *arg) { (void)arg; other(); return 0; }

int main(void) {
    pthread_t a, b;
    pthread_create(&a, 0, w1, 0);
    pthread_create(&b, 0, w2, 0);
    pthread_join(a, 0);
    pthread_join(b, 0);
    return 0;
}
