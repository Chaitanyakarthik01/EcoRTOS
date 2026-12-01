/* src/energy_model.c - activity-based energy accounting and battery depletion
 *
 * Energy = power x time, in simulation units.
 *  - Idle power is charged for all elapsed simulated time (ticks).
 *  - Each completed job adds (active - idle + device power) x its declared cost.
 * Costs are declared in app_config.h, so results do not depend on host speed. */
#include "FreeRTOS.h"
#include "task.h"

#include "app_config.h"
#include "energy_model.h"

static double     capacityUnits = BATTERY_CAPACITY_UNITS;   /* can be overridden at run time */
static double     batteryUnits;
static double     consumedUnits;
static TickType_t lastIdleTick;
static EnergyMode currentMode;

/* Declared cost of one job, in milliseconds */
static double job_cost_ms(TaskId id)
{
    switch (id)
    {
        case TASK_SENSOR:        return SENSOR_WORK_MS;
        case TASK_PROCESSING:    return PROCESSING_WORK_MS;
        case TASK_COMMUNICATION: return COMMUNICATION_WORK_MS;
        case TASK_LOGGING:       return LOGGING_WORK_MS;
        default:                 return 0.0;
    }
}

/* Extra device power drawn while the job runs */
static double device_power(TaskId id)
{
    switch (id)
    {
        case TASK_SENSOR:        return SENSOR_POWER;
        case TASK_COMMUNICATION: return RADIO_POWER;
        case TASK_LOGGING:       return LOGGING_POWER;
        default:                 return 0.0;   /* Processing uses only the CPU */
    }
}

double EnergyModel_JobEnergy(TaskId id)
{
    return (CPU_ACTIVE_POWER - CPU_IDLE_POWER + device_power(id)) * (job_cost_ms(id) / 1000.0);
}

static void charge(double units)
{
    consumedUnits += units;
    batteryUnits  -= units;
    if (batteryUnits < 0.0) { batteryUnits = 0.0; }
}

/* Worse states are entered immediately; better states only once the battery is
 * HYSTERESIS points above the threshold, so the mode does not flap near a boundary. */
static EnergyMode next_mode(double percent, EnergyMode current)
{
    EnergyMode raw;
    double needed = 0.0;

    if      (percent > BATTERY_NORMAL_ABOVE) { raw = ENERGY_NORMAL;    }
    else if (percent > BATTERY_SAVING_ABOVE) { raw = ENERGY_SAVING;    }
    else if (percent > BATTERY_LOW_ABOVE)    { raw = ENERGY_LOW_POWER; }
    else                                     { raw = ENERGY_CRITICAL;  }

    if (raw >= current)
    {
        return raw;
    }

    switch (current)
    {
        case ENERGY_CRITICAL:  needed = BATTERY_LOW_ABOVE    + BATTERY_HYSTERESIS; break;
        case ENERGY_LOW_POWER: needed = BATTERY_SAVING_ABOVE + BATTERY_HYSTERESIS; break;
        case ENERGY_SAVING:    needed = BATTERY_NORMAL_ABOVE + BATTERY_HYSTERESIS; break;
        default:               break;
    }

    return (percent > needed) ? raw : current;
}

/* Caller must hold the critical section */
static void sync_idle_and_mode(void)
{
    TickType_t now     = xTaskGetTickCount();
    double     seconds = (double)(now - lastIdleTick) * portTICK_PERIOD_MS / 1000.0;

    lastIdleTick = now;
    charge(CPU_IDLE_POWER * seconds);
    currentMode = next_mode(100.0 * batteryUnits / capacityUnits, currentMode);
}

void EnergyModel_Init(void)
{
    batteryUnits  = capacityUnits;
    consumedUnits = 0.0;
    lastIdleTick  = xTaskGetTickCount();
    currentMode   = ENERGY_NORMAL;
}

void EnergyModel_ChargeJob(TaskId id)
{
    taskENTER_CRITICAL();
    sync_idle_and_mode();
    charge(EnergyModel_JobEnergy(id));
    currentMode = next_mode(100.0 * batteryUnits / capacityUnits, currentMode);
    taskEXIT_CRITICAL();
}

double EnergyModel_GetBattery(void)
{
    double percent;

    taskENTER_CRITICAL();
    sync_idle_and_mode();
    percent = 100.0 * batteryUnits / capacityUnits;
    taskEXIT_CRITICAL();

    return percent;
}

double EnergyModel_GetConsumed(void)
{
    double units;

    taskENTER_CRITICAL();
    sync_idle_and_mode();
    units = consumedUnits;
    taskEXIT_CRITICAL();

    return units;
}

EnergyMode EnergyModel_GetMode(void)
{
    EnergyMode mode;

    taskENTER_CRITICAL();
    sync_idle_and_mode();
    mode = currentMode;
    taskEXIT_CRITICAL();

    return mode;
}

int EnergyModel_IsDepleted(void)
{
    int depleted;

    taskENTER_CRITICAL();
    sync_idle_and_mode();
    depleted = (batteryUnits <= 0.0);
    taskEXIT_CRITICAL();

    return depleted;
}

const char *EnergyModel_ModeName(EnergyMode mode)
{
    switch (mode)
    {
        case ENERGY_NORMAL:    return "NORMAL";
        case ENERGY_SAVING:    return "ENERGY SAVING";
        case ENERGY_LOW_POWER: return "LOW POWER";
        case ENERGY_CRITICAL:  return "CRITICAL";
        default:               return "UNKNOWN";
    }
}

void EnergyModel_SetCapacity(double units)
{
    capacityUnits = units;   /* call before EnergyModel_Init() */
}

double EnergyModel_GetCapacity(void)
{
    return capacityUnits;
}
