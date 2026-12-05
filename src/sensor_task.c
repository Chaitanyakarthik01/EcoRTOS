/* src/sensor_task.c - M2 version: produces simulated readings into sensorQueue */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_config.h"
#include "sim_work.h"
#include "task_monitor.h"
#include "energy_model.h"
#include "sensor_task.h"
#include "data_source.h"
#include "alert_state.h"

/* Created in main.c: Sensor -> Processing */
extern QueueHandle_t sensorQueue;

void SensorTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();
    uint32_t sequence = 0;
    uint32_t dropped = 0;

    (void) pvParameters;

    for (;;)
    {
        TaskMonitor_JobBegin(TASK_SENSOR);

        SensorData sample;

        simulate_cpu_work_ms(SENSOR_WORK_MS);
        EnergyModel_ChargeJob(TASK_SENSOR);

        sample.sequence     = sequence++;
        sample.timestamp_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);

        if (DataSource_Active())
        {
            /* Recorded real (modelled) value for the current simulated time */
            sample.temperature = DataSource_At(sample.timestamp_ms);
            sample.humidity    = 0.0f;
        }
        else
        {
            /* Deterministic simulated values: repeatable across runs and policies */
            sample.temperature = 25.0f + (float)(sample.sequence % 10) * 0.2f;
            sample.humidity    = 60.0f + (float)(sample.sequence % 5);
        }

        AlertState_Reading(sample.temperature, sample.timestamp_ms);   /* what the node has seen */

        /* Do not block: a full queue means Processing is behind, so drop and count */
        if (xQueueSend(sensorQueue, &sample, 0) == pdPASS)
        {
            printf("[%6lu ms] Sensor        : seq=%lu value=%.1f humidity=%.0f\n",
                   (unsigned long)sample.timestamp_ms,
                   (unsigned long)sample.sequence,
                   sample.temperature, sample.humidity);
        }
        else
        {
            dropped++;
            printf("[%6lu ms] Sensor        : seq=%lu DROPPED (queue full, total dropped=%lu)\n",
                   (unsigned long)sample.timestamp_ms,
                   (unsigned long)sample.sequence,
                   (unsigned long)dropped);
        }

        TaskMonitor_JobEnd(TASK_SENSOR);
        TaskMonitor_WaitNextPeriod(TASK_SENSOR, &lastWakeTime);
    }
}
