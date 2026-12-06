#include <pthread.h>
int main(void){
    pthread_mutex_t m;
    int rc = pthread_mutex_init(&m, 0);
    if (rc != 0) {
        pthread_mutex_lock(&m);
    }
    return 0;
}
