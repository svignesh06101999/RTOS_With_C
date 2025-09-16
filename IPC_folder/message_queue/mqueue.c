#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <mqueue.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#define QUEUE_NAME  "/my_thread_queue"
#define MAX_SIZE    1024
#define MSG_COUNT   5

void* sender_thread(void* arg) {
    mqd_t mq = mq_open(QUEUE_NAME, O_WRONLY | O_CREAT, 0644, NULL);
    if (mq == -1) {
        perror("mq_open sender");
        pthread_exit(NULL);
    }

    for (int i = 0; i < MSG_COUNT; ++i) {
        char msg[MAX_SIZE];
        snprintf(msg, MAX_SIZE, "Message %d from sender thread", i + 1);
        if (mq_send(mq, msg, strlen(msg) + 1, 0) == -1) {
            perror("mq_send");
        } else {
            printf("Sender: Sent -> %s\n", msg);
        }
        sleep(1);
    }

    mq_close(mq);
    pthread_exit(NULL);
}

void* receiver_thread(void* arg) {
    mqd_t mq = mq_open(QUEUE_NAME, O_RDONLY);
    if (mq == -1) {
        perror("mq_open receiver");
        pthread_exit(NULL);
    }

    char buffer[MAX_SIZE];
    for (int i = 0; i < MSG_COUNT; ++i) {
        if (mq_receive(mq, buffer, MAX_SIZE, NULL) == -1) {
            perror("mq_receive");
        } else {
            printf("Receiver: Received -> %s\n", buffer);
        }
    }

    mq_close(mq);
    mq_unlink(QUEUE_NAME); // Clean up
    pthread_exit(NULL);
}

int main() {
    pthread_t sender, receiver;

    // Create threads
    pthread_create(&sender, NULL, sender_thread, NULL);
    pthread_create(&receiver, NULL, receiver_thread, NULL);

    // Wait for threads to finish
    pthread_join(sender, NULL);
    pthread_join(receiver, NULL);

    return 0;
}
