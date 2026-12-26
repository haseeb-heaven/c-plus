#include <cplus/cplus.h>
#include <pthread.h>
#include <stdio.h>
struct Cfg { int x; int y; };
static struct Cfg g_cfg;
static void work_on_copy(struct Cfg c) { c.x = 1; c.y = 2; }
CPLUS_NULLABLE static void *worker(void *arg) {
    (void)arg;
    for (int i = 0; i < 100; i++) work_on_copy(g_cfg);
    return NULL;
}
int main(void) {
    pthread_t a = 0, b = 0;
    pthread_create(&a, 0, worker, 0);
    pthread_create(&b, 0, worker, 0);
    pthread_join(a, 0);
    pthread_join(b, 0);
    printf("%d\n", g_cfg.x);
    return 0;
}
