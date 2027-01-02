#include <pthread.h>

static pthread_mutex_t ma = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mb = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t mc = PTHREAD_MUTEX_INITIALIZER;

static void *w1(void *arg) {
    (void)arg;
    pthread_mutex_lock(&ma);
    pthread_mutex_lock(&mb);
    pthread_mutex_unlock(&mb);
    pthread_mutex_unlock(&ma);
    return 0;
}
static void *w2(void *arg) {
    (void)arg;
    pthread_mutex_lock(&mb);
    pthread_mutex_lock(&mc);
    pthread_mutex_unlock(&mc);
    pthread_mutex_unlock(&mb);
    return 0;
}
static void *w3(void *arg) {
    (void)arg;
    pthread_mutex_lock(&mc);
    pthread_mutex_lock(&ma);
    pthread_mutex_unlock(&ma);
    pthread_mutex_unlock(&mc);
    return 0;
}

int main(void) {
    pthread_t a, b, c;
    pthread_create(&a, 0, w1, 0);
    pthread_create(&b, 0, w2, 0);
    pthread_create(&c, 0, w3, 0);
    pthread_join(a, 0); pthread_join(b, 0); pthread_join(c, 0);
    return 0;
}
