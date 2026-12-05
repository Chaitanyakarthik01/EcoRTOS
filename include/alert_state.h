/* include/alert_state.h - what the node knows about alarm episodes in the data (M6 extension) */
#ifndef ALERT_STATE_H
#define ALERT_STATE_H

#include <stdint.h>

/* The alarm limit (default ALARM_TEMPERATURE_C from app_config.h) */
void  AlertState_SetThreshold(float value);
float AlertState_Threshold(void);

/* The Sensor calls this for every reading it takes */
void AlertState_Reading(float value, uint32_t timeMs);

/* Communication calls this when a packet carrying an alarm leaves the node. firstAlarmMs and
 * lastAlarmMs are the times of the first and last alarm reading in that packet's batch, and
 * nowMs is the transmission time. Every episode that started at or before lastAlarmMs and
 * has not been alerted yet counts as alerted now. */
void AlertState_Delivered(uint32_t firstAlarmMs, uint32_t lastAlarmMs, uint32_t nowMs);

/* Event mode: when on, the energy policies protect responsiveness while an alarm is active */
void AlertState_SetEventMode(int on);
int  AlertState_EventMode(void);

/* 1 if an alarm-level reading was taken within the last holdMs milliseconds */
int AlertState_Active(uint32_t nowMs, uint32_t holdMs);

unsigned long AlertState_Readings(void);      /* readings above the limit that the node took      */
unsigned long AlertState_Episodes(void);      /* separate alarm episodes that the node saw         */
unsigned long AlertState_Alerts(void);        /* episodes whose first alert has left the node      */
double        AlertState_AvgDelayMs(void);    /* average time from the start of an episode to its first alert */
uint32_t      AlertState_MaxDelayMs(void);    /* longest time from the start of an episode to its first alert */

#endif
