#include <cplus/cplus.h>
#include <pthread.h>
#include <stdio.h>
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_count;
CPLUS_NULLABLE static void *worker(void *arg) {
    (void)arg;
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < 1000; i++) g_count++;
    pthread_mutex_unlock(&g_lock);
    return NULL;
}
int main(void) {
    pthread_t a, b;
    if (pthread_create(&a, 0, worker, 0) != 0) return 1;
    if (pthread_create(&b, 0, worker, 0) != 0) return 1;
    pthread_join(a, 0);
    pthread_join(b, 0);
    printf("%d\n", g_count);
    return 0;
}
