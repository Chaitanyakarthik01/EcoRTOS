/* src/experiment_log.c - writes one CSV row per period and ends the run.
 * The run ends when the battery is depleted or the maximum duration is reached.
 * Logging overhead is not charged to the energy model: it is measurement, not workload. */
#include <stdio.h>
#include <stdlib.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "energy_model.h"
#include "task_monitor.h"
#include "experiment_log.h"
#include "processing_task.h"
#include "alert_state.h"

static FILE    *csv = NULL;
static uint32_t maxDurationSec = 0;
static const char *policyName = "baseline";

static const char *mode_token(EnergyMode mode)
{
    switch (mode)
    {
        case ENERGY_NORMAL:    return "NORMAL";
        case ENERGY_SAVING:    return "SAVING";
        case ENERGY_LOW_POWER: return "LOW_POWER";
        case ENERGY_CRITICAL:  return "CRITICAL";
        default:               return "UNKNOWN";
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

void ExperimentLog_Init(const char *csvPath, uint32_t maxDuration)
{
    maxDurationSec = maxDuration;

    if (csvPath != NULL)
    {
        csv = fopen(csvPath, "w");
        if (csv == NULL)
        {
            printf("ERROR: cannot open %s for writing\n", csvPath);
            exit(1);
        }
        fprintf(csv, "time_s,battery_pct,energy_consumed,mode,sensor_jobs,processing_jobs,"
                     "communication_jobs,logging_jobs,deadline_misses,cpu_total_pct\n");
    }
}

void ExperimentLog_SetPolicy(const char *name)
{
    policyName = name;
}

static void write_row(double timeS)
{
    if (csv == NULL) { return; }

    fprintf(csv, "%.1f,%.2f,%.1f,%s,%lu,%lu,%lu,%lu,%lu,%.2f\n",
            timeS,
            EnergyModel_GetBattery(),
            EnergyModel_GetConsumed(),
            mode_token(EnergyModel_GetMode()),
            (unsigned long)TaskMonitor_Get(TASK_SENSOR)->executions,
            (unsigned long)TaskMonitor_Get(TASK_PROCESSING)->executions,
            (unsigned long)TaskMonitor_Get(TASK_COMMUNICATION)->executions,
            (unsigned long)TaskMonitor_Get(TASK_LOGGING)->executions,
            total_misses(),
            TaskMonitor_TotalCpuPercent());
    fflush(csv);   /* keep the data even if the run is interrupted */
}

static void finish(const char *reason, double timeS)
{
    printf("\n===== EXPERIMENT SUMMARY =====\n");
    printf("Policy            : %s\n", policyName);
    printf("Event mode        : %s\n", AlertState_EventMode() ? "on" : "off");
    printf("End reason        : %s\n", reason);
    printf("Simulated time    : %.1f s\n", timeS);
    printf("Energy consumed   : %.1f units\n", EnergyModel_GetConsumed());
    printf("Battery remaining : %.2f %%\n", EnergyModel_GetBattery());
    printf("Jobs (S/P/C/L)    : %lu / %lu / %lu / %lu\n",
           (unsigned long)TaskMonitor_Get(TASK_SENSOR)->executions,
           (unsigned long)TaskMonitor_Get(TASK_PROCESSING)->executions,
           (unsigned long)TaskMonitor_Get(TASK_COMMUNICATION)->executions,
           (unsigned long)TaskMonitor_Get(TASK_LOGGING)->executions);
    printf("Deadline misses   : %lu\n", total_misses());
    printf("Alarm readings    : %lu\n", ProcessingTask_AlarmReadings());
    printf("Alarm episodes    : %lu seen by the node\n", AlertState_Episodes());
    printf("Episodes alerted  : %lu of %lu\n", AlertState_Alerts(), AlertState_Episodes());
    printf("Alert delay       : average %.1f s, longest %.1f s (episode start to first alert)\n",
           AlertState_AvgDelayMs() / 1000.0, (double)AlertState_MaxDelayMs() / 1000.0);
    printf("Average CPU       : %.2f %%\n", TaskMonitor_TotalCpuPercent());

    if (csv != NULL) { fclose(csv); }
    exit(0);
}

void ExperimentLogTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    (void) pvParameters;

    for (;;)
    {
        double timeS = (double)xTaskGetTickCount() * portTICK_PERIOD_MS / 1000.0;

        write_row(timeS);

        if (EnergyModel_IsDepleted())
        {
            finish("battery depleted", timeS);
        }
        if (maxDurationSec > 0 && timeS >= (double)maxDurationSec)
        {
            finish("maximum duration reached", timeS);
        }

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(LOGGER_PERIOD_MS));
    }
}
