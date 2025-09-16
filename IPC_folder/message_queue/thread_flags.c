#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define FLAG_SET 1
#define FLAG_CLEAR 0

pthread_mutex_t flag_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t flag_cond = PTHREAD_COND_INITIALIZER;

int thread_flag = FLAG_CLEAR;

void* thread_waiter(void* arg) {
    printf("Waiter thread: Waiting for flag...\n");

    pthread_mutex_lock(&flag_mutex);
    while (thread_flag == FLAG_CLEAR) {
        pthread_cond_wait(&flag_cond, &flag_mutex);
    }
    printf("Waiter thread: Flag received!\n");
    pthread_mutex_unlock(&flag_mutex);

    return NULL;
}

void* thread_setter(void* arg) {
    sleep(2); // Simulate some work
    pthread_mutex_lock(&flag_mutex);
    thread_flag = FLAG_SET;
    printf("Setter thread: Setting flag and signaling...\n");
    pthread_cond_signal(&flag_cond);
    pthread_mutex_unlock(&flag_mutex);

    return NULL;
}

int main() {
    pthread_t waiter, setter;

    pthread_create(&waiter, NULL, thread_waiter, NULL);
    pthread_create(&setter, NULL, thread_setter, NULL);

    pthread_join(waiter, NULL);
    pthread_join(setter, NULL);

    pthread_mutex_destroy(&flag_mutex);
    pthread_cond_destroy(&flag_cond);

    return 0;
}
