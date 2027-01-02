#include <pthread.h>

static int g[8];
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

static void *worker(void *arg) {
    (void)arg;
    int i = 0;
    while (i < 8) {
        pthread_mutex_lock(&m);
        g[i] = 1;
        pthread_mutex_unlock(&m);
        i++;
    }
    return 0;
}

int main(void) {
    pthread_t t;
    pthread_create(&t, 0, worker, 0);
    int x = g[0];
    pthread_join(t, 0);
    return x;
}
