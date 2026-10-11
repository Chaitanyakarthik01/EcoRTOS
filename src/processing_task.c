/* src/processing_task.c - M1 version: periodic task with simulated CPU work */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "sim_work.h"

void ProcessingTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    (void) pvParameters;

    for (;;)
    {
        simulate_cpu_work(PROCESSING_WORK_ITERATIONS);

        printf("[%6lu ms] Processing    : processing data\n",
               (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(PROCESSING_PERIOD_MS));
    }
}
