/* src/sensor_task.c - M1 version: periodic task with simulated CPU work */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "sim_work.h"
#include "sensor_task.h"

void SensorTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    (void) pvParameters;

    for (;;)
    {
        simulate_cpu_work(SENSOR_WORK_ITERATIONS);

        printf("[%6lu ms] Sensor        : reading data\n",
               (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));

        /* Fixed-rate wake-up: no drift, unlike vTaskDelay() */
        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}
