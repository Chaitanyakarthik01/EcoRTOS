/* src/processing_task.c - M2 version: drains sensorQueue every period and summarises the batch */
#include <stdio.h>
#include <float.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_config.h"
#include "sim_work.h"
#include "task_monitor.h"
#include "energy_model.h"
#include "sensor_task.h"
#include "processing_task.h"
#include "alert_state.h"

/* Created in main.c */
extern QueueHandle_t sensorQueue;      /* Sensor     -> Processing    */
extern QueueHandle_t processedQueue;   /* Processing -> Communication */

void ProcessingTask_SetAlarmThreshold(float value)
{
    AlertState_SetThreshold(value);
}

unsigned long ProcessingTask_AlarmReadings(void)
{
    return AlertState_Readings();
}

void ProcessingTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    float    window[PROCESSING_AVG_WINDOW] = { 0 };   /* ring buffer of recent temperatures */
    uint32_t windowIndex = 0;
    uint32_t windowCount = 0;
    uint32_t dropped     = 0;

    (void) pvParameters;

    for (;;)
    {
        TaskMonitor_JobBegin(TASK_PROCESSING);

        SensorData    sample;
        ProcessedData result;
        uint32_t      count = 0;

        result.first_sequence = 0;
        result.last_sequence  = 0;
        result.min_temperature = FLT_MAX;
        result.max_temperature = -FLT_MAX;
        result.alarm = 0;
        result.first_alarm_ms = 0;
        result.last_alarm_ms  = 0;

        /* Drain everything that arrived since the last wake-up (non-blocking) */
        while (xQueueReceive(sensorQueue, &sample, 0) == pdPASS)
        {
            if (count == 0)
            {
                result.first_sequence = sample.sequence;
            }
            result.last_sequence = sample.sequence;
            count++;

            if (sample.temperature < result.min_temperature) { result.min_temperature = sample.temperature; }
            if (sample.temperature > result.max_temperature) { result.max_temperature = sample.temperature; }
            if (sample.temperature > AlertState_Threshold())
            {
                if (!result.alarm) { result.first_alarm_ms = sample.timestamp_ms; }
                result.last_alarm_ms = sample.timestamp_ms;
                result.alarm = 1;
            }

            window[windowIndex] = sample.temperature;
            windowIndex = (windowIndex + 1) % PROCESSING_AVG_WINDOW;
            if (windowCount < PROCESSING_AVG_WINDOW) { windowCount++; }
        }

        if (count > 0)
        {
            float sum = 0.0f;

            simulate_cpu_work_ms(PROCESSING_WORK_MS);   /* one job per wake-up */
            EnergyModel_ChargeJob(TASK_PROCESSING);

            for (uint32_t i = 0; i < windowCount; i++) { sum += window[i]; }

            result.sample_count   = count;
            result.moving_average = sum / (float)windowCount;

            printf("[%6lu ms] Processing    : seq=%lu..%lu n=%lu avg=%.2f min=%.1f max=%.1f alarm=%s\n",
                   (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS),
                   (unsigned long)result.first_sequence, (unsigned long)result.last_sequence,
                   (unsigned long)count, result.moving_average,
                   result.min_temperature, result.max_temperature,
                   result.alarm ? "YES" : "no");

            if (xQueueSend(processedQueue, &result, 0) != pdPASS)
            {
                dropped++;
                printf("[%6lu ms] Processing    : processedQueue full, summary dropped (total=%lu)\n",
                       (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS),
                       (unsigned long)dropped);
            }
        }
        else
        {
            TaskMonitor_JobSkip(TASK_PROCESSING);   /* empty wake-up: not counted as a job */
            printf("[%6lu ms] Processing    : no new samples\n",
                   (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
        }

        TaskMonitor_JobEnd(TASK_PROCESSING);
        TaskMonitor_WaitNextPeriod(TASK_PROCESSING, &lastWakeTime);
    }
}
