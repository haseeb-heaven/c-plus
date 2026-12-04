#include <pthread.h>
#include <stddef.h>
static void *w(void *a){ (void)a; return a; }
int main(void){
    pthread_t t;
    int rc = pthread_create(&t, 0, w, 0);
    if (rc != 0) return 1;
    pthread_join(t, 0);
    return 0;
}
