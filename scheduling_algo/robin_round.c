#include <windows.h>
#include <stdio.h>

#define NUM_TASKS 3
// Reduce these defaults to make simulation faster; you can restore larger values if you want slower, longer runs.
#define TIME_SLICE_MS 200
#define ITERATIONS 1
// We'll set per-task work explicitly below so tasks have different durations

typedef struct {
    int id;
    int current_iter;
    int remaining_ms; // remaining time in current iteration
    int done;
} Task;

int main() {
    Task tasks[NUM_TASKS];
    // Different per-task work durations (ms): task1=150, task2=300, task3=450
    int per_task_work[NUM_TASKS] = {150, 300, 450};
    for (int i = 0; i < NUM_TASKS; ++i) {
        tasks[i].id = i + 1;
        tasks[i].current_iter = 1;
        tasks[i].remaining_ms = per_task_work[i];
        tasks[i].done = 0;
    }

    int tasks_left = NUM_TASKS;
    printf("Starting deterministic Round-Robin scheduler (single-core simulation)\n");

    while (tasks_left > 0) {
        for (int i = 0; i < NUM_TASKS && tasks_left > 0; ++i) {
            Task* t = &tasks[i];
            if (t->done) continue;

            printf("Task %d: resuming iteration %d, remaining %d ms\n", t->id, t->current_iter, t->remaining_ms);

            int slice = TIME_SLICE_MS;
            int ran = 0;
            while (slice > 0 && !t->done) {
                // simulate 1 ms of CPU-bound work using a busy-wait for precision
                // (Sleep(1) may oversleep due to OS scheduling and cause slow wall-clock progress)
                LARGE_INTEGER freq, start, now;
                QueryPerformanceFrequency(&freq);
                QueryPerformanceCounter(&start);
                double target = (double)freq.QuadPart / 1000.0; // 1 ms worth of ticks
                do {
                    QueryPerformanceCounter(&now);
                } while ((double)(now.QuadPart - start.QuadPart) < target);
                --t->remaining_ms;
                --slice;
                ++ran;

                if (t->remaining_ms <= 0) {
                    printf("Task %d: completed iteration %d\n", t->id, t->current_iter);
                    if (t->current_iter >= ITERATIONS) {
                        t->done = 1;
                        --tasks_left;
                        printf("Task %d: finished all iterations\n", t->id);
                        break;
                    } else {
                        t->current_iter++;
                        // reset remaining for next iteration using per_task_work
                        t->remaining_ms = per_task_work[t->id - 1];
                        // If still have slice left, continue executing next iteration in same slice
                    }
                }
            }

            if (!t->done && slice == 0) {
                // timeslice expired and task still has remaining work
                printf("Task %d: preempted after %d ms (remaining %d ms)\n", t->id, ran, t->remaining_ms);
            }
        }
    }

    printf("All tasks completed. Exiting program.\n");
    return 0;
}
