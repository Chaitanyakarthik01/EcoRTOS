/* src/main.c - creates the queues and the four sensor-node tasks, starts the scheduler */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_config.h"
#include "sensor_task.h"
#include "processing_task.h"
#include "task_monitor.h"

extern void CommunicationTask(void *pvParameters);
extern void LoggingTask(void *pvParameters);

/* Data-flow queues */
QueueHandle_t sensorQueue    = NULL;   /* Sensor     -> Processing    */
QueueHandle_t processedQueue = NULL;   /* Processing -> Communication */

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

    printf("\n=== EcoRTOS Simulation (M3) ===\n");

    TaskMonitor_Init();

    sensorQueue    = xQueueCreate(SENSOR_QUEUE_LENGTH,    sizeof(SensorData));
    processedQueue = xQueueCreate(PROCESSED_QUEUE_LENGTH, sizeof(ProcessedData));

    if (sensorQueue == NULL || processedQueue == NULL)
    {
        printf("ERROR: queue creation failed\n");
        return 1;
    }

    if (!create_task(SensorTask,        "Sensor",        SENSOR_PRIORITY)        ||
        !create_task(ProcessingTask,    "Processing",    PROCESSING_PRIORITY)    ||
        !create_task(CommunicationTask, "Communication", COMMUNICATION_PRIORITY) ||
        !create_task(LoggingTask,       "Logging",       LOGGING_PRIORITY)       ||
        !create_task(TaskMonitor,       "Monitor",       MONITOR_PRIORITY))
    {
        return 1;
    }

    vTaskStartScheduler();

    /* Should never be reached */
    printf("Scheduler stopped.\n");
    return 0;
}
