/* src/main.c - creates the queues and the four sensor-node tasks, starts the scheduler */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_config.h"
#include "sensor_task.h"
#include "processing_task.h"
#include "task_monitor.h"
#include "energy_model.h"
#include "experiment_log.h"
#include "energy_manager.h"
#include "adaptive_policy.h"
#include "demo_view.h"
#include "data_source.h"
#include "alert_state.h"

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

int main(int argc, char **argv)
{
    const char *csvPath = NULL;
    const char *policyName = "baseline";
    double      batteryUnits = 0.0;   /* 0 = use the battery size from app_config.h */
    int         showDemo = 0;         /* 1 = print the live system view */
    int         eventMode = 0;        /* 1 = keep important tasks at normal rates during alarms */
    const char *dataPath = NULL;      /* recorded values to replay (see --data) */
    unsigned    dataOffset = 0;       /* skip this many values at the start of the file */
    float       alarmThreshold = -1.0f;   /* negative = keep the default from app_config.h */
    uint32_t    maxDurationSec = 0;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--csv") == 0 && i + 1 < argc)
        {
            csvPath = argv[++i];
        }
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc)
        {
            maxDurationSec = (uint32_t)atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--battery") == 0 && i + 1 < argc)
        {
            batteryUnits = atof(argv[++i]);
            if (batteryUnits <= 0.0)
            {
                printf("Invalid battery size (use a positive number of units)\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "--data") == 0 && i + 1 < argc)
        {
            dataPath = argv[++i];
        }
        else if (strcmp(argv[i], "--offset") == 0 && i + 1 < argc)
        {
            dataOffset = (unsigned)atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--alarm") == 0 && i + 1 < argc)
        {
            alarmThreshold = (float)atof(argv[++i]);
        }
        else if (strcmp(argv[i], "--events") == 0)
        {
            eventMode = 1;
        }
        else if (strcmp(argv[i], "--demo") == 0)
        {
            showDemo = 1;
        }
        else if (strcmp(argv[i], "--policy") == 0 && i + 1 < argc)
        {
            policyName = argv[++i];
        }
        else
        {
            printf("Usage: %s [--csv file.csv] [--duration seconds] [--policy baseline|battery_aware|adaptive] [--battery units] [--demo] [--data file] [--offset hours] [--alarm value] [--events]\n", argv[0]);
            return 1;
        }
    }

    if (strcmp(policyName, "baseline") != 0 && strcmp(policyName, "battery_aware") != 0 &&
        strcmp(policyName, "adaptive") != 0)
    {
        printf("Unknown policy: %s (use baseline, battery_aware or adaptive)\n", policyName);
        return 1;
    }

    setvbuf(stdout, NULL, _IOLBF, 0);   /* line-buffered: output survives pipes and Ctrl+C */

    printf("\n=== EcoRTOS Simulation (M6) ===\n");

    TaskMonitor_Init();
    if (batteryUnits > 0.0)
    {
        EnergyModel_SetCapacity(batteryUnits);
    }
    EnergyModel_Init();
    ExperimentLog_Init(csvPath, maxDurationSec);
    ExperimentLog_SetPolicy(policyName);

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
        !create_task(TaskMonitor,       "Monitor",       MONITOR_PRIORITY)       ||
        !create_task(ExperimentLogTask, "ExpLog",        LOGGER_PRIORITY))
    {
        return 1;
    }

    if (strcmp(policyName, "battery_aware") == 0)
    {
        if (!create_task(EnergyManagerTask, "EnergyMgr", ENERGY_MANAGER_PRIORITY))
        {
            return 1;
        }
    }

    if (strcmp(policyName, "adaptive") == 0)
    {
        if (!create_task(AdaptiveTask, "Adaptive", ENERGY_MANAGER_PRIORITY))
        {
            return 1;
        }
    }

    if (showDemo)
    {
        if (!create_task(DemoViewTask, "Demo", ENERGY_MANAGER_PRIORITY))
        {
            return 1;
        }
    }

    printf("Policy: %s\n", policyName);
    printf("Battery: %.0f units\n", EnergyModel_GetCapacity());
    if (eventMode)
    {
        AlertState_SetEventMode(1);
        printf("Event mode: on (alarm hold %d s)\n", ALERT_HOLD_S);
    }

    if (alarmThreshold >= 0.0f)
    {
        ProcessingTask_SetAlarmThreshold(alarmThreshold);
        printf("Alarm threshold: %.1f\n", alarmThreshold);
    }

    if (dataPath != NULL)
    {
        int n = DataSource_Load(dataPath, dataOffset);

        if (n <= 0)
        {
            printf("ERROR: could not read values from %s\n", dataPath);
            return 1;
        }
        printf("Data: %s (%d values from value number %u, one value per simulated second)\n", dataPath, n, dataOffset);
    }

    vTaskStartScheduler();

    /* Should never be reached */
    printf("Scheduler stopped.\n");
    return 0;
}
