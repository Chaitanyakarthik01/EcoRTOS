/* src/logging_task.c - M1 version: periodic task with simulated CPU work */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "sim_work.h"

void LoggingTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    (void) pvParameters;

    for (;;)
    {
        simulate_cpu_work(LOGGING_WORK_ITERATIONS);

        printf("[%6lu ms] Logging       : diagnostic record\n",
               (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(LOGGING_PERIOD_MS));
    }
}
