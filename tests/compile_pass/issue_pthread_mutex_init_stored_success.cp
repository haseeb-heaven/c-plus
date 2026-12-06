#include <pthread.h>
int main(void){
    pthread_mutex_t m;
    int rc = pthread_mutex_init(&m, 0);
    if (rc != 0) return 1;
    return 0;
}
