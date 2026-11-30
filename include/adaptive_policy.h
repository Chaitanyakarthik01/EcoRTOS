/* include/adaptive_policy.h - adaptive energy-utility policy (M6) */
#ifndef ADAPTIVE_POLICY_H
#define ADAPTIVE_POLICY_H

/* Once a period, combines battery level, task criticality, estimated energy cost,
 * CPU load and deadline misses into one energy-pressure value, and slows down
 * or switches off tasks in proportion to how little they are worth. */
void AdaptiveTask(void *pvParameters);

#endif
