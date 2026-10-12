/* src/communication_task.c - M2 version: batches processed summaries into one simulated transmission */
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "app_config.h"
#include "sim_work.h"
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
            simulate_cpu_work(COMMUNICATION_WORK_ITERATIONS);   /* radio / protocol cost */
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
            printf("[%6lu ms] Communication : nothing to transmit\n",
                   (unsigned long)(xTaskGetTickCount() * portTICK_PERIOD_MS));
        }

        (void) xTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(COMMUNICATION_PERIOD_MS));
    }
}
