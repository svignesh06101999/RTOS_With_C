#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#define NUM_TASKS 3
#define SIMULATION_TIME_MS 25000

typedef struct {
    int id;
    int period_ms;
    int execution_time_ms;
    // Scheduling state
    unsigned long long next_release_ms; // absolute time (GetTickCount64)
    unsigned long long deadline_ms;     // absolute deadline for current job
    int remaining_ms;                   // remaining execution for current job
} Task;

Task tasks[NUM_TASKS] = {
    {1, 1000, 200, 0, 0, 0},
    {2, 2000, 300, 0, 0, 0},
    // Make task 3 long so it will be preempted by earlier deadlines
    {3, 4000, 2500, 0, 0, 0}
};

void print_timestamp(const char* message, int task_id) {
    SYSTEMTIME time;
    GetLocalTime(&time);
    printf("[%02d:%02d:%02d.%03d] Task %d: %s\n",
           time.wHour, time.wMinute, time.wSecond, time.wMilliseconds,
           task_id, message);
}

int main() {
    // Initialize release times to start at t0
    unsigned long long t0 = GetTickCount64();
    for (int i = 0; i < NUM_TASKS; ++i) {
        tasks[i].next_release_ms = t0; // first release at start
        tasks[i].deadline_ms = 0;
        tasks[i].remaining_ms = 0;
    }

    printf("Starting deterministic EDF scheduler (single-core simulation)\n");

    unsigned long long tend = t0 + SIMULATION_TIME_MS;
    unsigned long long now = t0;

    int current = -1; // index of currently running task

    // High-resolution counters for busy-waiting 1 ms slices
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);

    while ((now = GetTickCount64()) < tend) {
        // Process releases
        for (int i = 0; i < NUM_TASKS; ++i) {
            while (tasks[i].next_release_ms <= now) {
                // New job released
                if (tasks[i].remaining_ms > 0) {
                    // previous job not finished — queue the new job (accumulate remaining)
                    tasks[i].remaining_ms += tasks[i].execution_time_ms;
                } else {
                    tasks[i].remaining_ms = tasks[i].execution_time_ms;
                }
                tasks[i].deadline_ms = tasks[i].next_release_ms + tasks[i].period_ms;
                print_timestamp("released", tasks[i].id);
                tasks[i].next_release_ms += tasks[i].period_ms;
            }
        }

        // Pick ready job with earliest deadline
        int pick = -1;
        unsigned long long best_dead = (unsigned long long)-1;
        for (int i = 0; i < NUM_TASKS; ++i) {
            if (tasks[i].remaining_ms > 0 && tasks[i].deadline_ms < best_dead) {
                best_dead = tasks[i].deadline_ms;
                pick = i;
            }
        }

        if (pick == -1) {
            // idle: sleep a short time until next release or end
            unsigned long long next_t = tend;
            for (int i = 0; i < NUM_TASKS; ++i) if (tasks[i].next_release_ms < next_t) next_t = tasks[i].next_release_ms;
            unsigned long long sleep_ms = (next_t > now) ? (next_t - now) : 1;
            if (now + sleep_ms > tend) sleep_ms = tend - now;
            Sleep((DWORD)sleep_ms);
            continue;
        }

        // If we switched tasks, log preemption (for old) and running (for new)
        if (current != pick) {
            if (current != -1) {
                char buf[64];
                snprintf(buf, sizeof(buf), "preempted by Task %d", tasks[pick].id);
                print_timestamp(buf, tasks[current].id);
            }
            print_timestamp("running...", tasks[pick].id);
            current = pick;
        }

        // Run for 1 ms slice (busy-wait)
        LARGE_INTEGER start, cur;
        QueryPerformanceCounter(&start);
        double target = (double)freq.QuadPart / 1000.0; // ticks per ms
        do { QueryPerformanceCounter(&cur); } while ((double)(cur.QuadPart - start.QuadPart) < target);

        // advance time and decrement remaining
        now = GetTickCount64();
        tasks[pick].remaining_ms -= 1;

        // If job completed
        if (tasks[pick].remaining_ms <= 0) {
            print_timestamp("completed.", tasks[pick].id);
            current = -1;
            // continue — releases processed at top of loop
            continue;
        }

        // Check if any higher-priority (earlier deadline) job became ready to preempt
        for (int i = 0; i < NUM_TASKS; ++i) {
            if (i == pick) continue;
            if (tasks[i].remaining_ms > 0 && tasks[i].deadline_ms < tasks[pick].deadline_ms) {
                char buf[64];
                snprintf(buf, sizeof(buf), "preempted by Task %d", tasks[i].id);
                print_timestamp(buf, tasks[pick].id);
                current = -1; // force scheduler to pick the higher-deadline job next iteration
                break;
            }
        }
    }

    printf("EDF Scheduling simulation ended.\n");
    return 0;
}


// T1: P=500 ms, C=100 ms
// T2: P=1000 ms, C=150 ms
// T3: P=2000 ms, C=200 ms Total U = 0.2 + 0.15 + 0.1 = 0.45 (well under 1). This shows periodic release ordering and occasional preemption but mostly each task finishes inside its period.