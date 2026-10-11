/* include/sensor_task.h */
#ifndef SENSOR_TASK_H
#define SENSOR_TASK_H

#include <stdint.h>

typedef struct
{
    uint32_t sequence;
    uint32_t timestamp_ms;
    float temperature;
    float humidity;
} SensorData;

void SensorTask(void *pvParameters);

#endif
