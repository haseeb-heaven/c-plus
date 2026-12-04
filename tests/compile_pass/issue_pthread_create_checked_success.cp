#include <pthread.h>
#include <stddef.h>
static void *w(void *a){ (void)a; return a; }
int main(void){
    pthread_t t;
    if (pthread_create(&t, 0, w, 0) != 0) return 1;
    pthread_join(t, 0);
    return 0;
}
