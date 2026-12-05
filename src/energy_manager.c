/* src/energy_manager.c - battery-aware policy (M5)
 *
 * Mechanism: the manager changes the period of each task, or disables it, through
 * the task monitor. A task picks up its new period at its next wake-up. A disabled
 * task sleeps (checking every 100 ms) until the manager enables it again.
 *
 * Policy: one row per energy state, one column per task (period in ms, 0 = disabled).
 * The NORMAL row uses the configured periods. The other rows follow the project handout.
 * In CRITICAL, Processing is reduced to a 10 s period and Communication to 10 s. */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "energy_model.h"
#include "task_monitor.h"
#include "energy_manager.h"
#include "alert_state.h"

static const uint32_t policy[4][TASK_COUNT] =
{
    /*                 Sensor              Processing           Communication           Logging              */
    /* NORMAL    */ { SENSOR_PERIOD_MS,    PROCESSING_PERIOD_MS, COMMUNICATION_PERIOD_MS, LOGGING_PERIOD_MS },
    /* SAVING    */ { 1000,                3000,                 5000,                    20000             },
    /* LOW_POWER */ { 2000,                5000,                 10000,                   0                 },
    /* CRITICAL  */ { 5000,                10000,                10000,                   0                 }
};

static void apply_policy(EnergyMode mode)
{
    for (int i = 0; i < TASK_COUNT; i++)
    {
        uint32_t period = policy[mode][i];

        if (period == 0)
        {
            TaskMonitor_SetEnabled((TaskId)i, 0);
        }
        else
        {
            TaskMonitor_SetPeriod((TaskId)i, period);
            TaskMonitor_SetEnabled((TaskId)i, 1);
        }
    }
}

void EnergyManagerTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();
    EnergyMode applied      = ENERGY_NORMAL;
    int        overlayOn    = 0;

    (void) pvParameters;

    apply_policy(applied);

    for (;;)
    {
        EnergyMode mode = EnergyModel_GetMode();

        if (mode != applied)
        {
            printf("[%6lu ms] EnergyManager : battery %.1f %%  %s -> %s\n",
                   (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS),
                   EnergyModel_GetBattery(),
                   EnergyModel_ModeName(applied),
                   EnergyModel_ModeName(mode));

            apply_policy(mode);
            applied = mode;
        }

        if (AlertState_EventMode())
        {
            int active = AlertState_Active((uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS),
                                           ALERT_HOLD_S * 1000U);

            if (active)
            {
                /* An alarm was seen recently: keep the important tasks at their normal rates */
                for (int i = 0; i < TASK_COUNT; i++)
                {
                    const TaskInfo *t = TaskMonitor_Get((TaskId)i);

                    if (t->criticality >= 3)
                    {
                        TaskMonitor_SetPeriod((TaskId)i, t->period_ms);
                        TaskMonitor_SetEnabled((TaskId)i, 1);
                    }
                }
                overlayOn = 1;
            }
            else if (overlayOn)
            {
                apply_policy(applied);   /* the alarm is over: back to the energy-saving schedule */
                overlayOn = 0;
            }
        }

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(ENERGY_MANAGER_PERIOD_MS));
    }
}
