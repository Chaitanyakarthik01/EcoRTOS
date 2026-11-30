/* include/energy_manager.h - energy-aware adaptation of task behavior (M5) */
#ifndef ENERGY_MANAGER_H
#define ENERGY_MANAGER_H

/* Watches the energy state and changes the periods of the tasks, or disables
 * them, according to the battery-aware policy table in energy_manager.c. */
void EnergyManagerTask(void *pvParameters);

#endif
