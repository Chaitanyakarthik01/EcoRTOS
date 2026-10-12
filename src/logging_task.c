/* src/logging_task.c - M2 version: periodically records diagnostic information */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_config.h"
#include "sim_work.h"

/* Created in main.c */
extern QueueHandle_t sensorQueue;      /* Sensor     -> Processing    */
extern QueueHandle_t processedQueue;   /* Processing -> Communication */

void LoggingTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();
    uint32_t   recordNumber = 0;

    (void) pvParameters;

    for (;;)
    {
        simulate_cpu_work(LOGGING_WORK_ITERATIONS);   /* cost of writing the record */
        recordNumber++;

        printf("[%6lu ms] Logging       : record #%lu uptime=%lu s sensorQ=%lu/%d processedQ=%lu/%d\n",
               (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS),
               (unsigned long)recordNumber,
               (unsigned long)(xTaskGetTickCount() / configTICK_RATE_HZ),
               (unsigned long)uxQueueMessagesWaiting(sensorQueue),    SENSOR_QUEUE_LENGTH,
               (unsigned long)uxQueueMessagesWaiting(processedQueue), PROCESSED_QUEUE_LENGTH);

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(LOGGING_PERIOD_MS));
    }
}
