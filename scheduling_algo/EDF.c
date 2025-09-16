#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NUM_TASKS 3
#define SIMULATION_TIME_MS 10000

typedef struct {
    int id;
    int period_ms;
    int execution_time_ms;
    DWORD next_deadline;
    HANDLE thread;
    DWORD thread_id;
} Task;

Task tasks[NUM_TASKS] = {
    {1, 1000, 200, 0, NULL, 0},
    {2, 2000, 300, 0, NULL, 0},
    {3, 4000, 400, 0, NULL, 0}
};

CRITICAL_SECTION lock;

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
        EnterCriticalSection(&lock);
        print_timestamp("running...", task->id);
        LeaveCriticalSection(&lock);

        Sleep(task->execution_time_ms);

        EnterCriticalSection(&lock);
        print_timestamp("completed.", task->id);
        LeaveCriticalSection(&lock);

        Sleep(task->period_ms - task->execution_time_ms);
        task->next_deadline = GetTickCount() + task->period_ms;
    }
    return 0;
}

void EDFScheduler() {
    DWORD start_time = GetTickCount();
    DWORD now;

    while ((now = GetTickCount()) - start_time < SIMULATION_TIME_MS) {
        // Find task with earliest deadline
        int earliest = -1;
        DWORD min_deadline = ~0U;
        for (int i = 0; i < NUM_TASKS; i++) {
            if (tasks[i].next_deadline <= now && tasks[i].next_deadline < min_deadline) {
                earliest = i;
                min_deadline = tasks[i].next_deadline;
            }
        }

        if (earliest != -1) {
            ResumeThread(tasks[earliest].thread);
            Sleep(tasks[earliest].execution_time_ms);
            SuspendThread(tasks[earliest].thread);
            tasks[earliest].next_deadline = now + tasks[earliest].period_ms;
        } else {
            Sleep(10); // idle wait
        }
    }
}

int main() {
    InitializeCriticalSection(&lock);

    for (int i = 0; i < NUM_TASKS; i++) {
        tasks[i].next_deadline = GetTickCount() + tasks[i].period_ms;
        tasks[i].thread = CreateThread(NULL, 0, TaskFunction, &tasks[i], CREATE_SUSPENDED, &tasks[i].thread_id);
    }

    printf("Starting EDF Scheduler Simulation...\n");
    EDFScheduler();

    for (int i = 0; i < NUM_TASKS; i++) {
        TerminateThread(tasks[i].thread, 0);
        CloseHandle(tasks[i].thread);
    }

    DeleteCriticalSection(&lock);
    printf("EDF Scheduling simulation ended.\n");
    return 0;
}
