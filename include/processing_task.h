/* include/processing_task.h - output record of the Processing task */
#ifndef PROCESSING_TASK_H
#define PROCESSING_TASK_H

#include <stdint.h>

/* One summary produced from a batch of sensor samples */
typedef struct
{
    uint32_t first_sequence;       /* sequence number of first sample in batch */
    uint32_t last_sequence;        /* sequence number of last sample in batch  */
    uint32_t sample_count;         /* number of samples in this batch          */
    float    moving_average;       /* moving average of recent temperatures    */
    float    min_temperature;      /* minimum temperature in this batch        */
    float    max_temperature;      /* maximum temperature in this batch        */
    int      alarm;                /* 1 if the threshold was exceeded          */
    uint32_t first_alarm_ms;       /* time of the first alarm reading in the batch (0 = none) */
    uint32_t last_alarm_ms;        /* time of the last alarm reading in the batch (0 = none)  */
} ProcessedData;

void ProcessingTask(void *pvParameters);

/* Overrides ALARM_TEMPERATURE_C from app_config.h (used with recorded data) */
void ProcessingTask_SetAlarmThreshold(float value);

/* Number of readings above the alarm limit that Processing has seen */
unsigned long ProcessingTask_AlarmReadings(void);

#endif
