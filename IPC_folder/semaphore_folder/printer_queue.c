#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define NUM_USERS 5
#define NUM_PRINTERS 2

sem_t printer_sem;

void print_timestamp(const char* message, int user_id) {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%H:%M:%S", t);
    printf("[%s] User %d: %s\n", time_str, user_id, message);
}

void* user_print(void* arg) {
    int user_id = *(int*)arg;

    print_timestamp("waiting to print...", user_id);
    sem_wait(&printer_sem); // Wait for a printer

    print_timestamp("started printing", user_id);
    sleep(2); // Simulate printing time
    print_timestamp("finished printing", user_id);

    sem_post(&printer_sem); // Release the printer
    return NULL;
}

int main() {
    pthread_t users[NUM_USERS];
    int user_ids[NUM_USERS];

    sem_init(&printer_sem, 0, NUM_PRINTERS); // Only 2 printers available

    for (int i = 0; i < NUM_USERS; i++) {
        user_ids[i] = i + 1;
        pthread_create(&users[i], NULL, user_print, &user_ids[i]);
    }

    for (int i = 0; i < NUM_USERS; i++) {
        pthread_join(users[i], NULL);
    }

    sem_destroy(&printer_sem);
    return 0;
}


