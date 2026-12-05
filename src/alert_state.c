/* src/alert_state.c - what the node knows about alarm episodes in the data
 *
 * An episode is a run of consecutive readings above the limit. The node sees an episode
 * when one of its readings is above the limit after a reading that was not, so a node that
 * reads less often can miss short episodes completely. */
#include "app_config.h"
#include "alert_state.h"

static float         threshold   = ALARM_TEMPERATURE_C;
static int           lastAbove   = 0;
static int           haveAlarm   = 0;
static uint32_t      lastAlarmMs = 0;
static unsigned long readings    = 0;
static unsigned long episodes    = 0;
static unsigned long alerts      = 0;
static uint64_t      delaySumMs  = 0;
static uint32_t      delayMaxMs  = 0;

#define PENDING_MAX 32
static uint32_t      pendingStart[PENDING_MAX];   /* episodes seen but not yet alerted */
static unsigned      pendingCount = 0;

static int eventMode = 0;

void AlertState_SetEventMode(int on)
{
    eventMode = on;
}

int AlertState_EventMode(void)
{
    return eventMode;
}

void AlertState_SetThreshold(float value)
{
    threshold = value;
}

float AlertState_Threshold(void)
{
    return threshold;
}

void AlertState_Reading(float value, uint32_t timeMs)
{
    int above = (value > threshold);

    if (above)
    {
        readings++;
        if (!lastAbove)
        {
            episodes++;
            if (pendingCount < PENDING_MAX)
            {
                pendingStart[pendingCount++] = timeMs;
            }
        }
        lastAlarmMs = timeMs;
        haveAlarm   = 1;
    }
    lastAbove = above;
}

void AlertState_Delivered(uint32_t firstAlarmMs, uint32_t lastAlarmMs, uint32_t nowMs)
{
    unsigned keep = 0;

    (void) firstAlarmMs;

    for (unsigned i = 0; i < pendingCount; i++)
    {
        if (pendingStart[i] <= lastAlarmMs)
        {
            uint32_t delay = nowMs - pendingStart[i];

            alerts++;
            delaySumMs += delay;
            if (delay > delayMaxMs)
            {
                delayMaxMs = delay;
            }
        }
        else
        {
            pendingStart[keep++] = pendingStart[i];
        }
    }
    pendingCount = keep;
}

int AlertState_Active(uint32_t nowMs, uint32_t holdMs)
{
    return haveAlarm && ((nowMs - lastAlarmMs) <= holdMs);
}

unsigned long AlertState_Readings(void) { return readings; }
unsigned long AlertState_Episodes(void) { return episodes; }
unsigned long AlertState_Alerts(void)   { return alerts;   }
uint32_t      AlertState_MaxDelayMs(void) { return delayMaxMs; }

double AlertState_AvgDelayMs(void)
{
    return (alerts > 0) ? (double)delaySumMs / (double)alerts : 0.0;
}
