#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

int counter = 0;
pthread_mutex_t lock;

void* increment_thread(void* arg) {
    pthread_mutex_lock(&lock);
    counter++;
    printf("Increment Thread: Counter incremented to %d\n", counter);
    //pthread_mutex_unlock(&lock);

    sleep(1);  // Delay

    //pthread_mutex_lock(&lock);
    counter++;
    printf("Increment Thread: Counter incremented to %d\n", counter);
    pthread_mutex_unlock(&lock);

    return NULL;
}

void* print_thread(void* arg) {
    for (int i = 0; i < 5; ++i) {
        pthread_mutex_lock(&lock);
        printf("Print Thread: Counter value is %d\n", counter);
        pthread_mutex_unlock(&lock);
        sleep(1);  // Delay between prints
    }
    return NULL;
}

int main() {
    pthread_t t1, t2;

    pthread_mutex_init(&lock, NULL);

    pthread_create(&t1, NULL, increment_thread, NULL);
    pthread_create(&t2, NULL, print_thread, NULL);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    pthread_mutex_destroy(&lock);

    return 0;
}
