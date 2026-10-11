/* src/main.c - M1: creates the four sensor-node tasks and starts the scheduler */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "sensor_task.h"

extern void ProcessingTask(void *pvParameters);
extern void CommunicationTask(void *pvParameters);
extern void LoggingTask(void *pvParameters);

static int create_task(TaskFunction_t fn, const char *name, UBaseType_t priority)
{
    if (xTaskCreate(fn, name, APP_TASK_STACK_SIZE, NULL, priority, NULL) != pdPASS)
    {
        printf("ERROR: could not create task %s\n", name);
        return 0;
    }
    return 1;
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);   /* line-buffered: output survives pipes and Ctrl+C */

    printf("\n=== EcoRTOS Simulation (M1) ===\n");

    if (!create_task(SensorTask,        "Sensor",        SENSOR_PRIORITY)        ||
        !create_task(ProcessingTask,    "Processing",    PROCESSING_PRIORITY)    ||
        !create_task(CommunicationTask, "Communication", COMMUNICATION_PRIORITY) ||
        !create_task(LoggingTask,       "Logging",       LOGGING_PRIORITY))
    {
        return 1;
    }

    vTaskStartScheduler();

    /* Should never be reached */
    printf("Scheduler stopped.\n");
    return 0;
}
