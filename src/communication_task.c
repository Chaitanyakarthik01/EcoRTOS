/* src/communication_task.c - M1 version: periodic task with simulated CPU work */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "sim_work.h"

void CommunicationTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    (void) pvParameters;

    for (;;)
    {
        simulate_cpu_work(COMMUNICATION_WORK_ITERATIONS);

        printf("[%6lu ms] Communication : simulated transmission\n",
               (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(COMMUNICATION_PERIOD_MS));
    }
}
