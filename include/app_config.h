/* include/app_config.h - single place for all tunable application parameters */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Task periods (ms) */
#define SENSOR_PERIOD_MS          1000
#define PROCESSING_PERIOD_MS      2000
#define COMMUNICATION_PERIOD_MS   5000
#define LOGGING_PERIOD_MS        10000

/* Task priorities (higher number = higher priority) */
#define SENSOR_PRIORITY              3
#define PROCESSING_PRIORITY          2
#define COMMUNICATION_PRIORITY       4
#define LOGGING_PRIORITY             1

/* Simulated CPU work per job (loop iterations); placeholders, calibrated later */
#define SENSOR_WORK_ITERATIONS        100000UL
#define PROCESSING_WORK_ITERATIONS    400000UL
#define COMMUNICATION_WORK_ITERATIONS 300000UL
#define LOGGING_WORK_ITERATIONS       100000UL

/* Queue lengths (number of items) */
#define SENSOR_QUEUE_LENGTH          16
#define PROCESSED_QUEUE_LENGTH        8

/* Stack size for each application task (FreeRTOS stack units) */
#define APP_TASK_STACK_SIZE          ( configMINIMAL_STACK_SIZE * 2 )

/* Simulation duration for one experiment (seconds) */
#define EXPERIMENT_DURATION_SEC       300


/* Processing parameters */
#define PROCESSING_AVG_WINDOW         5        /* moving average over last N samples */
#define ALARM_TEMPERATURE_C           26.5f    /* alarm when a sample exceeds this    */


/* Simulated CPU cost per job, in milliseconds of CPU time (used by simulate_cpu_work_ms).
 * Chosen so CPU load is realistic: Sensor 2%, Processing 4%, Communication 3%, Logging 0.8%. */
#define SENSOR_WORK_MS                 20
#define PROCESSING_WORK_MS             80
#define COMMUNICATION_WORK_MS         150
#define LOGGING_WORK_MS                80


/* Task criticality: 1 = least important ... 5 = most important */
#define SENSOR_CRITICALITY             5
#define PROCESSING_CRITICALITY         3
#define COMMUNICATION_CRITICALITY      5
#define LOGGING_CRITICALITY            1

/* Monitor task: prints the system status report */
#define MONITOR_PERIOD_MS           5000
#define MONITOR_PRIORITY               5

#endif
