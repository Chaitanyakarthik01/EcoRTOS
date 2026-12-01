/* include/energy_model.h - simulated energy consumption and battery (M4) */
#ifndef ENERGY_MODEL_H
#define ENERGY_MODEL_H

#include "task_monitor.h"   /* TaskId */

/* Energy states, from healthiest to most constrained */
typedef enum
{
    ENERGY_NORMAL = 0,
    ENERGY_SAVING,
    ENERGY_LOW_POWER,
    ENERGY_CRITICAL
} EnergyMode;

void EnergyModel_Init(void);

/* Overrides the battery size from app_config.h. Call before EnergyModel_Init(). */
void   EnergyModel_SetCapacity(double units);
double EnergyModel_GetCapacity(void);

/* Charge the extra energy of one completed job (active CPU plus sensor/radio/log device) */
void EnergyModel_ChargeJob(TaskId id);

/* Energy in units that one job of this task costs above idle */
double EnergyModel_JobEnergy(TaskId id);

double      EnergyModel_GetBattery(void);    /* percent, 0 to 100                   */
double      EnergyModel_GetConsumed(void);   /* total energy consumed, units        */
EnergyMode  EnergyModel_GetMode(void);       /* current energy state (with hysteresis) */
int         EnergyModel_IsDepleted(void);    /* 1 when the battery is empty         */
const char *EnergyModel_ModeName(EnergyMode mode);

#endif
