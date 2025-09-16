#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <windows.h>
#include<unistd.h>

sem_t sem;

void* task(void* arg) {
    sem_wait(&sem); // Wait (decrement)
    printf("Thread %ld entered critical section\n", (long)arg);
    Sleep(1000); // Simulate work
    printf("Thread %ld leaving critical section\n", (long)arg);
    sem_post(&sem); // Signal (increment)
    return NULL;
}

int main() {
    pthread_t threads[5];

    sem_init(&sem, 0, 2); // Allow 2 threads concurrently

    for (long i = 0; i < 5; i++) {
        pthread_create(&threads[i], NULL, task, (void*)i);
    }

    for (int i = 0; i < 5; i++) {
        pthread_join(threads[i], NULL);
    }

    sem_destroy(&sem);
    return 0;
}
