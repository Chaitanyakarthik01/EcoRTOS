/* src/communication_task.c - M2 version: batches processed summaries into one simulated transmission */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_config.h"
#include "sim_work.h"
#include "task_monitor.h"
#include "energy_model.h"
#include "processing_task.h"

/* Created in main.c: Processing -> Communication */
extern QueueHandle_t processedQueue;

void CommunicationTask(void *pvParameters)
{
    TickType_t lastWakeTime = xTaskGetTickCount();
    uint32_t   packetsSent  = 0;

    (void) pvParameters;

    for (;;)
    {
        TaskMonitor_JobBegin(TASK_COMMUNICATION);

        ProcessedData item;
        uint32_t summaries = 0;
        uint32_t samples   = 0;
        uint32_t alarms    = 0;
        uint32_t firstSeq  = 0;
        uint32_t lastSeq   = 0;
        float    lastAvg   = 0.0f;

        /* Collect every summary produced since the last transmission (non-blocking) */
        while (xQueueReceive(processedQueue, &item, 0) == pdPASS)
        {
            if (summaries == 0)
            {
                firstSeq = item.first_sequence;
            }
            lastSeq = item.last_sequence;
            lastAvg = item.moving_average;
            samples += item.sample_count;
            if (item.alarm) { alarms++; }
            summaries++;
        }

        if (summaries > 0)
        {
            simulate_cpu_work_ms(COMMUNICATION_WORK_MS);   /* radio / protocol cost */
            EnergyModel_ChargeJob(TASK_COMMUNICATION);
            packetsSent++;

            printf("[%6lu ms] Communication : TX packet #%lu seq=%lu..%lu summaries=%lu samples=%lu alarms=%lu last_avg=%.2f\n",
                   (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS),
                   (unsigned long)packetsSent,
                   (unsigned long)firstSeq, (unsigned long)lastSeq,
                   (unsigned long)summaries, (unsigned long)samples,
                   (unsigned long)alarms, lastAvg);
        }
        else
        {
            TaskMonitor_JobSkip(TASK_COMMUNICATION);   /* empty wake-up: not counted as a job */
            printf("[%6lu ms] Communication : nothing to transmit\n",
                   (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
        }

        TaskMonitor_JobEnd(TASK_COMMUNICATION);
        TaskMonitor_WaitNextPeriod(TASK_COMMUNICATION, &lastWakeTime);
    }
}
