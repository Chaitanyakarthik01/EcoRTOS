/* src/adaptive_policy.c - adaptive energy-utility policy (M6)
 *
 * Decision loop, once per ENERGY_MANAGER_PERIOD_MS:
 *   1. Read the battery, the CPU load and the deadline misses.
 *   2. Combine them into one energy pressure between 0 (relaxed) and 1 (severe):
 *        pressure = max(battery term, CPU term) + deadline term, limited to 0..1
 *        battery term = (100 - battery percent) / 100
 *        CPU term     = how far the CPU load is above ADAPT_CPU_LIMIT_PERCENT
 *        deadline term= ADAPT_DEADLINE_PRESSURE if a deadline was missed since last time
 *   3. Rank the tasks by utility = criticality / energy per job.
 *        importance = utility divided by the best utility (1 = most worth keeping)
 *   4. Slow each task in proportion to how little it is worth:
 *        period = nominal period x (1 + (MAX_STRETCH - 1) x pressure x (1 - importance))
 *      A task whose criticality is at or below ADAPT_DISABLE_CRITICALITY is switched
 *      off once the pressure reaches ADAPT_DISABLE_PRESSURE.
 * With this the most valuable task (best utility) always keeps its nominal period. */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "energy_model.h"
#include "task_monitor.h"
#include "adaptive_policy.h"
#include "alert_state.h"

static double utility[TASK_COUNT];      /* criticality / energy per job                  */
static double importance[TASK_COUNT];   /* utility relative to the best task, 0 to 1     */

static double clamp01(double x)
{
    if (x < 0.0) { return 0.0; }
    if (x > 1.0) { return 1.0; }
    return x;
}

static void compute_importance(void)
{
    double best = 0.0;

    for (int i = 0; i < TASK_COUNT; i++)
    {
        utility[i] = (double)TaskMonitor_Get((TaskId)i)->criticality
                   / EnergyModel_JobEnergy((TaskId)i);
        if (utility[i] > best) { best = utility[i]; }
    }

    for (int i = 0; i < TASK_COUNT; i++)
    {
        importance[i] = utility[i] / best;
    }
}

static unsigned long total_misses(void)
{
    unsigned long misses = 0;

    for (int i = 0; i < TASK_COUNT; i++)
    {
        misses += (unsigned long)TaskMonitor_Get((TaskId)i)->deadline_misses;
    }
    return misses;
}

static void print_period(const TaskInfo *t)
{
    if (t->enabled)
    {
        printf("%lu", (unsigned long)t->current_period_ms);
    }
    else
    {
        printf("off");
    }
}

void AdaptiveTask(void *pvParameters)
{
    TickType_t    lastWakeTime = xTaskGetTickCount();
    unsigned long lastMisses   = 0;
    unsigned long seconds      = 0;

    (void) pvParameters;

    compute_importance();

    printf("Adaptive policy: utility (criticality / energy per job)  S=%.2f P=%.2f C=%.2f L=%.2f\n",
           utility[TASK_SENSOR], utility[TASK_PROCESSING],
           utility[TASK_COMMUNICATION], utility[TASK_LOGGING]);

    for (;;)
    {
        double        batteryTerm  = (100.0 - EnergyModel_GetBattery()) / 100.0;
        double        cpuTerm      = clamp01((TaskMonitor_TotalCpuPercent() - ADAPT_CPU_LIMIT_PERCENT)
                                             / (100.0 - ADAPT_CPU_LIMIT_PERCENT));
        unsigned long misses       = total_misses();
        double        deadlineTerm = (misses > lastMisses) ? ADAPT_DEADLINE_PRESSURE : 0.0;
        double        pressure     = clamp01(((batteryTerm > cpuTerm) ? batteryTerm : cpuTerm) + deadlineTerm);

        lastMisses = misses;

        /* Event mode: while an alarm is active, the important tasks keep their normal periods */
        int eventHold = AlertState_EventMode() &&
                        AlertState_Active((uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS),
                                          ALERT_HOLD_S * 1000U);

        for (int i = 0; i < TASK_COUNT; i++)
        {
            const TaskInfo *t = TaskMonitor_Get((TaskId)i);

            if (t->criticality <= ADAPT_DISABLE_CRITICALITY && pressure >= ADAPT_DISABLE_PRESSURE)
            {
                TaskMonitor_SetEnabled((TaskId)i, 0);
            }
            else
            {
                double stretch = 1.0 + (ADAPT_MAX_STRETCH - 1.0) * pressure * (1.0 - importance[i]);

                if (eventHold && t->criticality >= 3)
                {
                    stretch = 1.0;
                }

                TaskMonitor_SetPeriod((TaskId)i, (uint32_t)((double)t->period_ms * stretch + 0.5));
                TaskMonitor_SetEnabled((TaskId)i, 1);
            }
        }

        seconds++;
        if (seconds % ADAPT_REPORT_EVERY_S == 0)
        {
            printf("[%6lu ms] Adaptive      : pressure %.2f  periods S/P/C/L = ",
                   (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS), pressure);
            print_period(TaskMonitor_Get(TASK_SENSOR));        printf("/");
            print_period(TaskMonitor_Get(TASK_PROCESSING));    printf("/");
            print_period(TaskMonitor_Get(TASK_COMMUNICATION)); printf("/");
            print_period(TaskMonitor_Get(TASK_LOGGING));       printf(" ms\n");
        }

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(ENERGY_MANAGER_PERIOD_MS));
    }
}
