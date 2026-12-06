#include <pthread.h>
int main(void){
    pthread_cond_t c;
    pthread_cond_init(&c, 0);
    pthread_cond_wait(&c, 0);
    return 0;
}
