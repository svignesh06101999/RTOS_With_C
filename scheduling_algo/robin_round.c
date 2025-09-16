#include <windows.h>
#include <stdio.h>

#define NUM_TASKS 3
#define TIME_SLICE_MS 200

HANDLE threads[NUM_TASKS];
DWORD thread_ids[NUM_TASKS];
int task_done[NUM_TASKS] = {0}; // Track completion

DWORD WINAPI TaskFunction(LPVOID param) {
    int id = (int)(size_t)param;
    for (int i = 0; i < 5; i++) {
        printf("Task %d: iteration %d\n", id, i + 1);
        Sleep(100); // simulate work
    }
    printf("Task %d: finished\n", id);
    task_done[id - 1] = 1; // Mark task as done
    return 0;
}

void RoundRobinScheduler() {
    int all_done = 0;

    while (!all_done) {
        all_done = 1;
        for (int i = 0; i < NUM_TASKS; i++) {
            if (task_done[i] == 0) {
                all_done = 0;
                ResumeThread(threads[i]);
                Sleep(TIME_SLICE_MS);
                SuspendThread(threads[i]);
            }
        }
    }
}

int main() {
    // Create threads in suspended state
    for (int i = 0; i < NUM_TASKS; i++) {
        threads[i] = CreateThread(NULL, 0, TaskFunction, (LPVOID)(size_t)(i + 1), CREATE_SUSPENDED, &thread_ids[i]);
    }

    printf("Starting Round Robin Scheduler...\n");
    RoundRobinScheduler();

    // Wait for threads to finish and clean up
    for (int i = 0; i < NUM_TASKS; i++) {
        WaitForSingleObject(threads[i], INFINITE);
        CloseHandle(threads[i]);
    }

    printf("All tasks completed. Exiting program.\n");
    return 0;
}
