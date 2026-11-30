/* src/task_monitor.c - records per-task execution data and prints a periodic status report */
#include <stdio.h>
#include <time.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "sim_work.h"
#include "task_monitor.h"
#include "energy_model.h"

#define DISABLED_POLL_MS 100   /* how often a disabled task checks whether it was re-enabled */

static TaskInfo  tasks[TASK_COUNT];
static uint64_t  jobStartCpuUs[TASK_COUNT];   /* thread CPU clock at the start of the current job */
static int       jobSkipped[TASK_COUNT];      /* 1 = this wake-up did no work, do not count it  */
static uint64_t  startRealUs;                 /* real (monotonic) time when monitoring began      */
static TickType_t startTick;                  /* FreeRTOS tick count when monitoring began        */

static uint64_t monotonic_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)ts.tv_nsec / 1000ULL;
}

void TaskMonitor_Init(void)
{
    tasks[TASK_SENSOR] = (TaskInfo){ "Sensor", SENSOR_PERIOD_MS, SENSOR_PERIOD_MS,
                                     SENSOR_CRITICALITY, 0, 0, 0, SENSOR_PERIOD_MS, 1 };
    tasks[TASK_PROCESSING] = (TaskInfo){ "Processing", PROCESSING_PERIOD_MS, PROCESSING_PERIOD_MS,
                                         PROCESSING_CRITICALITY, 0, 0, 0, PROCESSING_PERIOD_MS, 1 };
    tasks[TASK_COMMUNICATION] = (TaskInfo){ "Communication", COMMUNICATION_PERIOD_MS, COMMUNICATION_PERIOD_MS,
                                            COMMUNICATION_CRITICALITY, 0, 0, 0, COMMUNICATION_PERIOD_MS, 1 };
    tasks[TASK_LOGGING] = (TaskInfo){ "Logging", LOGGING_PERIOD_MS, LOGGING_PERIOD_MS,
                                      LOGGING_CRITICALITY, 0, 0, 0, LOGGING_PERIOD_MS, 1 };

    startRealUs = monotonic_us();
    startTick   = xTaskGetTickCount();
}

void TaskMonitor_JobBegin(TaskId id)
{
    jobStartCpuUs[id] = thread_cpu_time_us();
}

void TaskMonitor_JobEnd(TaskId id)
{
    uint64_t used = thread_cpu_time_us() - jobStartCpuUs[id];

    if (jobSkipped[id])
    {
        jobSkipped[id] = 0;   /* empty wake-up: not counted as a job */
        return;
    }

    tasks[id].total_runtime_us += used;
    tasks[id].executions++;
}

void TaskMonitor_JobSkip(TaskId id)
{
    jobSkipped[id] = 1;
}

void TaskMonitor_WaitNextPeriod(TaskId id, TickType_t *lastWakeTime)
{
    /* xTaskDelayUntil returns pdFALSE when the wake-up time had already passed,
     * which means the job took longer than its period: a deadline miss. */
    BaseType_t wasDelayed = xTaskDelayUntil(lastWakeTime,
                                            pdMS_TO_TICKS(tasks[id].current_period_ms));

    if (wasDelayed == pdFALSE)
    {
        tasks[id].deadline_misses++;
    }

    /* A disabled task sleeps here until the energy manager enables it again,
     * then restarts its period from the current time. */
    if (!tasks[id].enabled)
    {
        while (!tasks[id].enabled)
        {
            vTaskDelay(pdMS_TO_TICKS(DISABLED_POLL_MS));
        }
        *lastWakeTime = xTaskGetTickCount();
    }
}

const TaskInfo *TaskMonitor_Get(TaskId id)
{
    return &tasks[id];
}

void TaskMonitor_SetPeriod(TaskId id, uint32_t periodMs)
{
    tasks[id].current_period_ms = periodMs;   /* takes effect at the next wake-up */
}

void TaskMonitor_SetEnabled(TaskId id, int enabled)
{
    tasks[id].enabled = enabled ? 1 : 0;
}

int TaskMonitor_IsEnabled(TaskId id)
{
    return tasks[id].enabled;
}

double TaskMonitor_TotalCpuPercent(void)
{
    uint64_t elapsedRealUs = monotonic_us() - startRealUs;
    uint64_t runtimeUs     = 0;

    if (elapsedRealUs == 0) { return 0.0; }

    for (int i = 0; i < TASK_COUNT; i++)
    {
        runtimeUs += tasks[i].total_runtime_us;
    }

    return 100.0 * (double)runtimeUs / (double)elapsedRealUs;
}

void TaskMonitor(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    (void) pvParameters;

    for (;;)
    {
        uint64_t elapsedRealUs = monotonic_us() - startRealUs;
        uint64_t elapsedSimMs  = (uint64_t)(xTaskGetTickCount() - startTick) * portTICK_PERIOD_MS;
        double   totalCpu      = 0.0;

        if (elapsedRealUs == 0) { elapsedRealUs = 1; }

        printf("\n===== SYSTEM STATUS @ %lu ms =====\n",
               (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
        printf("%-14s %8s %6s %10s %7s %8s\n",
               "Task", "Period", "Jobs", "AvgRun(ms)", "Misses", "CPU(%)");

        for (int i = 0; i < TASK_COUNT; i++)
        {
            const TaskInfo *t = &tasks[i];
            double avgMs = (t->executions > 0)
                         ? (double)t->total_runtime_us / (double)t->executions / 1000.0
                         : 0.0;
            double cpu   = 100.0 * (double)t->total_runtime_us / (double)elapsedRealUs;

            totalCpu += cpu;

            printf("%-14s %6lu ms %6lu %10.1f %7lu %8.2f\n",
                   t->name,
                   (unsigned long)t->current_period_ms,
                   (unsigned long)t->executions,
                   avgMs,
                   (unsigned long)t->deadline_misses,
                   cpu);
        }

        printf("Total CPU (4 tasks): %.2f %%   simulated/real clock ratio: %.3f\n",
               totalCpu, (double)elapsedSimMs * 1000.0 / (double)elapsedRealUs);
        printf("Battery: %.1f %%   mode: %s   energy consumed: %.1f units\n",
               EnergyModel_GetBattery(),
               EnergyModel_ModeName(EnergyModel_GetMode()),
               EnergyModel_GetConsumed());

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(MONITOR_PERIOD_MS));
    }
}
