/* include/experiment_log.h - CSV recording and end-of-run summary for experiments */
#ifndef EXPERIMENT_LOG_H
#define EXPERIMENT_LOG_H

#include <stdint.h>

/* csvPath may be NULL (no file). maxDurationSec of 0 means no time limit
 * (the run then ends only when the battery is depleted). */
void ExperimentLog_Init(const char *csvPath, uint32_t maxDurationSec);

void ExperimentLogTask(void *pvParameters);

#endif
