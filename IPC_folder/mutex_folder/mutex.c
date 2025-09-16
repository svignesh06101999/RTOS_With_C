#include <stdio.h>
#include <pthread.h>
#include <sys/time.h>
#include <unistd.h>

pthread_mutex_t lock;
int shared_counter = 0;

void* increment(void* arg) {
    const char* thread_name = (const char*)arg;
    struct timeval tv;

    for (int i = 0; i < 10; ++i) {
        pthread_mutex_lock(&lock);

        shared_counter++;

        gettimeofday(&tv, NULL);
        printf("[%ld.%06ld] %s incremented counter to %d\n",
               tv.tv_sec, tv.tv_usec, thread_name, shared_counter);

        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

int main() {
    pthread_t t1, t2;

    if (pthread_mutex_init(&lock, NULL) != 0) {
        printf("Mutex init failed\n");
        return 1;
    }

    pthread_create(&t1, NULL, increment, "Thread 1");
    pthread_create(&t2, NULL, increment, "Thread 2");

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    pthread_mutex_destroy(&lock);

    printf("Final counter value: %d\n", shared_counter);
    return 0;
}
