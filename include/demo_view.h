/* include/demo_view.h - live view of the system mode and the state of each task (M8) */
#ifndef DEMO_VIEW_H
#define DEMO_VIEW_H

/* Prints the system mode, the battery and the period of every task, whenever the energy
 * state changes and every DEMO_REPORT_EVERY_S seconds. Every line starts with "DEMO " so
 * that demo.sh can show only these lines. Switched on with the --demo option. */
void DemoViewTask(void *pvParameters);

#endif
