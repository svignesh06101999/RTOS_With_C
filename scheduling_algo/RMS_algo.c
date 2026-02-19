#include <windows.h>
#include <stdio.h>
#include <math.h>

#define NUM_TASKS 3

typedef struct {
    int id;
    int period_ms;
    int execution_time_ms;
    int priority;
} Task;

Task tasks[NUM_TASKS] = {
    {1, 4000, 1000, THREAD_PRIORITY_HIGHEST},
    {2, 6000, 2000, THREAD_PRIORITY_ABOVE_NORMAL},
    {3, 12000, 3000, THREAD_PRIORITY_NORMAL}
};

void print_timestamp(const char* message, int task_id) {
    SYSTEMTIME time;
    GetLocalTime(&time);
    printf("[%02d:%02d:%02d.%03d] Task %d: %s\n",
           time.wHour, time.wMinute, time.wSecond, time.wMilliseconds,
           task_id, message);
}

// Compute RMS priorities and check schedulability using Liu & Layland bound.
// Returns 1 on success, 0 on failure (unschedulable). Updates tasks[].priority.
int compute_rms_priorities(Task tasks[], int n) {
    // Create an array of indices so we can sort by period without moving Task objects.
    int idx[NUM_TASKS];
    for (int i = 0; i < n; ++i) idx[i] = i;

    // Simple insertion sort on indices by period (ascending: shorter period => higher priority)
    for (int i = 1; i < n; ++i) {
        int key = idx[i];
        int j = i - 1;
        while (j >= 0 && tasks[idx[j]].period_ms > tasks[key].period_ms) {
            idx[j+1] = idx[j];
            j--;
        }
        idx[j+1] = key;
    }

    // Assign Windows thread priorities based on rank (0 = highest urgency)
    for (int rank = 0; rank < n; ++rank) {
        int task_i = idx[rank];
        // Map rank to a THREAD_PRIORITY_* value. For up to 7 tasks distribute available levels.
        int win_prio;
        switch (rank) {
            case 0: win_prio = THREAD_PRIORITY_HIGHEST; break;
            case 1: win_prio = THREAD_PRIORITY_ABOVE_NORMAL; break;
            case 2: win_prio = THREAD_PRIORITY_NORMAL; break;
            case 3: win_prio = THREAD_PRIORITY_BELOW_NORMAL; break;
            case 4: win_prio = THREAD_PRIORITY_LOWEST; break;
            case 5: win_prio = THREAD_PRIORITY_IDLE; break;
            default: win_prio = THREAD_PRIORITY_NORMAL; break;
        }
        tasks[task_i].priority = win_prio;
    }

    // Compute utilization and Liu & Layland bound
    double U = 0.0;
    for (int i = 0; i < n; ++i) {
        if (tasks[i].period_ms <= 0) {
            printf("Invalid period for task %d\n", tasks[i].id);
            return 0;
        }
        if (tasks[i].execution_time_ms > tasks[i].period_ms) {
            printf("Warning: task %d execution_time_ms (%d) > period_ms (%d).\n",
                   tasks[i].id, tasks[i].execution_time_ms, tasks[i].period_ms);
        }
        U += (double)tasks[i].execution_time_ms / (double)tasks[i].period_ms;
    }

    double bound = n * (pow(2.0, 1.0 / n) - 1.0);
    printf("RMS assign priorities (shorter period => higher priority)\n");
    for (int i = 0; i < n; ++i) {
        printf(" Task %d: period=%dms exec=%dms assigned_priority=%d\n",
               tasks[i].id, tasks[i].period_ms, tasks[i].execution_time_ms, tasks[i].priority);
    }
    printf("Utilization U = %.4f, Liu-Layland bound for n=%d: %.4f\n", U, n, bound);

    if (U <= bound) {
        printf("Schedulability test: PASSED (using Liu & Layland sufficient condition).\n");
        return 1;
    } else {
        printf("Schedulability test: MAY FAIL (U > bound). RMS may still schedule some task sets but it's not guaranteed.\n");
        return 0;
    }
}

DWORD WINAPI TaskFunction(LPVOID param) {
    (void)param; // no longer used
    return 0;
}

int main() {
    // Deterministic single-core RMS scheduler (no worker threads) so preemption is modeled exactly.
    // Compute priorities and sort tasks by period (shorter period => higher priority)
    compute_rms_priorities(tasks, NUM_TASKS);

    // Build order[] where order[0] is highest priority (shortest period)
    int order[NUM_TASKS];
    for (int i = 0; i < NUM_TASKS; ++i) order[i] = i;
    for (int i = 0; i < NUM_TASKS - 1; ++i) {
        int best = i;
        for (int j = i + 1; j < NUM_TASKS; ++j) {
            if (tasks[order[j]].period_ms < tasks[order[best]].period_ms) best = j;
        }
        int tmp = order[i]; order[i] = order[best]; order[best] = tmp;
    }

    const ULONGLONG sim_ms = 10000ULL;
    ULONGLONG t0 = GetTickCount64();
    ULONGLONG t = t0;
    ULONGLONG tend = t0 + sim_ms;

    // next_release absolute times and remaining execution (ms)
    ULONGLONG next_release[NUM_TASKS];
    int remaining[NUM_TASKS];
    for (int i = 0; i < NUM_TASKS; ++i) {
        next_release[i] = t0; // all release at time 0
        remaining[i] = 0;
    }

    int current_running = -1; // index of currently running task

    while (t < tend) {
        t = GetTickCount64();

        // Process releases
        for (int i = 0; i < NUM_TASKS; ++i) {
            while (next_release[i] <= t) {
                if (remaining[i] > 0) {
                    printf("[%.3llu] Task %d: new job released but previous not finished (queueing)\n", (unsigned long long)(t - t0), tasks[i].id);
                    remaining[i] += tasks[i].execution_time_ms;
                } else {
                    remaining[i] = tasks[i].execution_time_ms;
                }
                print_timestamp("released", tasks[i].id);
                next_release[i] += tasks[i].period_ms;
            }
        }

        // If current_running exists and a higher-priority task became ready, preempt it immediately
        if (current_running != -1) {
            int cur_rank = -1;
            for (int kk = 0; kk < NUM_TASKS; ++kk) if (order[kk] == current_running) { cur_rank = kk; break; }
            if (cur_rank > 0) {
                for (int r = 0; r < cur_rank; ++r) {
                    int hj = order[r];
                    if (remaining[hj] > 0) {
                        char buf[64];
                        snprintf(buf, sizeof(buf), "preempted by Task %d", tasks[hj].id);
                        print_timestamp(buf, tasks[current_running].id);
                        current_running = -1; // force scheduler to pick the higher-priority task
                        break;
                    }
                }
            }
        }

        // Pick highest-priority ready task
        int run = -1;
        for (int k = 0; k < NUM_TASKS; ++k) {
            int i = order[k];
            if (remaining[i] > 0) { run = i; break; }
        }

        if (run == -1) {
            // No ready task; sleep until earliest next_release or end
            ULONGLONG next_t = tend;
            for (int i = 0; i < NUM_TASKS; ++i) if (next_release[i] < next_t) next_t = next_release[i];
            ULONGLONG sleep_ms = (next_t > t) ? (next_t - t) : 1;
            if (t + sleep_ms > tend) sleep_ms = tend - t;
            Sleep((DWORD)sleep_ms);
            continue;
        }

        // If we switched tasks, print running/resume
        if (current_running != run) {
            print_timestamp("running...", tasks[run].id);
            current_running = run;
        }

        // Compute time until next release of any higher-priority task
        ULONGLONG time_to_higher = (ULONGLONG)-1;
        // find rank of current in order
        int rank = 0;
        for (; rank < NUM_TASKS; ++rank) if (order[rank] == run) break;
        for (int r = 0; r < rank; ++r) {
            int j = order[r];
            if (next_release[j] > t) {
                ULONGLONG dt = next_release[j] - t;
                if (dt < time_to_higher) time_to_higher = dt;
            } else {
                time_to_higher = 0; break; // already ready
            }
        }
        if (time_to_higher == (ULONGLONG)-1) time_to_higher = tend - t; // no higher releases

        // Run for up to remaining[run], but stop if higher-priority release occurs
        ULONGLONG run_delta = remaining[run];
        if (time_to_higher < run_delta) run_delta = time_to_higher;
        if (t + run_delta > tend) run_delta = tend - t;

        if (run_delta == 0) {
            // allow loop to handle immediate releases
            continue;
        }

        // Run in 1 ms slices, checking for releases so we can preempt promptly
        ULONGLONG start_run = GetTickCount64();
        ULONGLONG ran = 0;
        while (ran < run_delta) {
            DWORD sleep_ms = 1;
            if (run_delta - ran < 1) sleep_ms = (DWORD)(run_delta - ran);
            Sleep(sleep_ms);
            ran += sleep_ms;

            // advance time and process any releases that occurred during this slice
            t = GetTickCount64();
            for (int i = 0; i < NUM_TASKS; ++i) {
                while (next_release[i] <= t) {
                    if (remaining[i] > 0) remaining[i] += tasks[i].execution_time_ms;
                    else remaining[i] = tasks[i].execution_time_ms;
                    print_timestamp("released", tasks[i].id);
                    next_release[i] += tasks[i].period_ms;
                }
            }

            // decrement the time we just consumed from the running task
            int dec = (int)sleep_ms;
            if (dec >= remaining[run]) {
                remaining[run] = 0;
                print_timestamp("completed.", tasks[run].id);
                current_running = -1;
                break;
            } else {
                remaining[run] -= dec;
            }

            // If any higher-priority job is now ready, preempt
            for (int r = 0; r < rank; ++r) {
                int hj = order[r];
                if (remaining[hj] > 0) {
                    char buf[64];
                    snprintf(buf, sizeof(buf), "preempted by Task %d", tasks[hj].id);
                    print_timestamp(buf, tasks[run].id);
                    current_running = -1;
                    ran = run_delta; // break outer
                    break;
                }
            }
        }
    }

    printf("Rate Monotonic Scheduling simulation ended.\n");
    return 0;
}
