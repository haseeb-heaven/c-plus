#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

static void *worker(void *arg) {
    (void)arg;
    for (;;) pause();
    return NULL;
}

int main(void) {
    pthread_t thread;
    int rc = pthread_create(&thread, NULL, worker, NULL);
    printf("thread=%d\n", rc);
    fflush(stdout);
    for (;;) pause();
    return 0;
}
