#include <pthread.h>
int main(void){
    pthread_cond_t c;
    int rc = pthread_cond_init(&c, 0);
    if (rc != 0) return 1;
    return 0;
}
