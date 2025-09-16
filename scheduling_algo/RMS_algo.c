#include <windows.h>
#include <stdio.h>

#define NUM_TASKS 3

typedef struct {
    int id;
    int period_ms;
    int execution_time_ms;
    int priority;
} Task;

Task tasks[NUM_TASKS] = {
    {1, 1000, 200, THREAD_PRIORITY_HIGHEST},
    {2, 2000, 300, THREAD_PRIORITY_ABOVE_NORMAL},
    {3, 4000, 400, THREAD_PRIORITY_NORMAL}
};

void print_timestamp(const char* message, int task_id) {
    SYSTEMTIME time;
    GetLocalTime(&time);
    printf("[%02d:%02d:%02d.%03d] Task %d: %s\n",
           time.wHour, time.wMinute, time.wSecond, time.wMilliseconds,
           task_id, message);
}

DWORD WINAPI TaskFunction(LPVOID param) {
    Task* task = (Task*)param;
    while (1) {
        print_timestamp("running...", task->id);
        Sleep(task->execution_time_ms);
        print_timestamp("completed.", task->id);
        Sleep(task->period_ms - task->execution_time_ms);
    }
    return 0;
}

int main() {
    HANDLE thread_handles[NUM_TASKS];

    for (int i = 0; i < NUM_TASKS; i++) {
        thread_handles[i] = CreateThread(
            NULL,
            0,
            TaskFunction,
            &tasks[i],
            0,
            NULL
        );
        SetThreadPriority(thread_handles[i], tasks[i].priority);
    }

    Sleep(10000); // Run simulation for 10 seconds

    for (int i = 0; i < NUM_TASKS; i++) {
        TerminateThread(thread_handles[i], 0);
        CloseHandle(thread_handles[i]);
    }

    printf("Rate Monotonic Scheduling simulation ended.\n");
    return 0;
}
