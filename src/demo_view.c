/* src/demo_view.c - live view of the system mode and the state of each task (M8) */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "energy_model.h"
#include "task_monitor.h"
#include "demo_view.h"

static void print_block(void)
{
    EnergyMode    mode    = EnergyModel_GetMode();
    double        battery = EnergyModel_GetBattery();
    unsigned long seconds = (unsigned long)(xTaskGetTickCount() / configTICK_RATE_HZ);

    printf("DEMO ------------------------------------------------------------\n");
    printf("DEMO SYSTEM MODE: %-14s (time %lu s)\n", EnergyModel_ModeName(mode), seconds);
    printf("DEMO Battery: %.0f %%    energy used: %.0f units\n", battery, EnergyModel_GetConsumed());

    for (int i = 0; i < TASK_COUNT; i++)
    {
        const TaskInfo *t = TaskMonitor_Get((TaskId)i);

        if (t->enabled)
        {
            printf("DEMO %-14s Period: %.1f s\n", t->name, (double)t->current_period_ms / 1000.0);
        }
        else
        {
            printf("DEMO %-14s DISABLED\n", t->name);
        }
    }
}

void DemoViewTask(void *pvParameters)
{
    TickType_t    lastWakeTime = xTaskGetTickCount();
    int           lastMode     = -1;
    unsigned long seconds      = 0;

    (void) pvParameters;

    for (;;)
    {
        int mode = (int)EnergyModel_GetMode();

        if (mode != lastMode && lastMode != -1)
        {
            /* Give the energy manager time to apply the new periods before showing them */
            vTaskDelay(pdMS_TO_TICKS(1200));
        }

        if (mode != lastMode || seconds % DEMO_REPORT_EVERY_S == 0)
        {
            print_block();
            lastMode = mode;
        }

        seconds++;
        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(1000));
    }
}
