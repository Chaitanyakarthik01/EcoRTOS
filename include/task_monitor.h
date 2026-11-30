/* include/task_monitor.h - per-task execution monitoring (M3) */
#ifndef TASK_MONITOR_H
#define TASK_MONITOR_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"

/* Index of each monitored task */
typedef enum
{
    TASK_SENSOR = 0,
    TASK_PROCESSING,
    TASK_COMMUNICATION,
    TASK_LOGGING,
    TASK_COUNT
} TaskId;

/* Everything the system knows about one task */
typedef struct
{
    const char *name;
    uint32_t    period_ms;          /* nominal period                              */
    uint32_t    deadline_ms;        /* relative deadline (equal to period in M3)   */
    uint8_t     criticality;        /* 1 (least important) .. 5 (most important)   */

    uint64_t    executions;         /* completed jobs                              */
    uint64_t    deadline_misses;    /* jobs that overran their period              */
    uint64_t    total_runtime_us;   /* CPU time used by all jobs, microseconds     */

    uint32_t    current_period_ms;  /* period now in force (changed by M5 policies)*/
    int         enabled;            /* 1 = running normally, 0 = disabled          */
} TaskInfo;

void TaskMonitor_Init(void);

/* Call around the real work of one job (not around the delay) */
void TaskMonitor_JobBegin(TaskId id);
void TaskMonitor_JobEnd(TaskId id);

/* Call instead of JobEnd's counting when a wake-up found nothing to do:
 * the empty wake-up is not counted as a job. Call it before TaskMonitor_JobEnd(). */
void TaskMonitor_JobSkip(TaskId id);

/* Replaces xTaskDelayUntil(): waits for the next period and records a deadline miss
 * if the job overran its period. */
void TaskMonitor_WaitNextPeriod(TaskId id, TickType_t *lastWakeTime);

const TaskInfo *TaskMonitor_Get(TaskId id);

/* Run-time control, used by the energy manager */
void TaskMonitor_SetPeriod(TaskId id, uint32_t periodMs);
void TaskMonitor_SetEnabled(TaskId id, int enabled);
int  TaskMonitor_IsEnabled(TaskId id);

/* CPU time used by the four tasks as a percentage of real elapsed time since start */
double TaskMonitor_TotalCpuPercent(void);

/* Periodic status-report task */
void TaskMonitor(void *pvParameters);

#endif
