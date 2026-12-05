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


/* Energy model: simulation units, not real hardware figures.
 * Power is in units per second; energy = power x time. */
#define CPU_ACTIVE_POWER           100.0   /* CPU while running a job                */
#define CPU_IDLE_POWER              20.0   /* CPU while idle (always drawn)          */
#define SENSOR_POWER                30.0   /* extra, while the sensor is sampling    */
#define RADIO_POWER                150.0   /* extra, while the radio is transmitting */
#define LOGGING_POWER               20.0   /* extra, while a log record is written   */

/* Battery */
#define BATTERY_CAPACITY_UNITS   10000.0   /* energy units in a full battery         */

/* Energy states: battery percentage thresholds */
#define BATTERY_NORMAL_ABOVE        60.0   /* NORMAL        : above 60%              */
#define BATTERY_SAVING_ABOVE        30.0   /* ENERGY SAVING : 30 to 60%              */
#define BATTERY_LOW_ABOVE           10.0   /* LOW POWER     : 10 to 30%; CRITICAL below */
#define BATTERY_HYSTERESIS           2.0   /* percentage points, avoids rapid switching */

/* Experiment logger: writes one CSV row per period and ends the run */
#define LOGGER_PERIOD_MS            1000
#define LOGGER_PRIORITY                6


/* Energy manager (M5): checks the energy state and applies the policy */
#define ENERGY_MANAGER_PERIOD_MS    1000
#define ENERGY_MANAGER_PRIORITY        5


/* Adaptive policy (M6): energy pressure and utility-based slowing of tasks */
#define ADAPT_MAX_STRETCH            4.0   /* the least important task may run up to 4x slower   */
#define ADAPT_DISABLE_PRESSURE       0.5   /* least critical tasks are switched off above this   */
#define ADAPT_DISABLE_CRITICALITY      1   /* criticality at or below which a task may be off    */
#define ADAPT_CPU_LIMIT_PERCENT     60.0   /* CPU load above this adds energy pressure           */
#define ADAPT_DEADLINE_PRESSURE      0.25  /* pressure added when a deadline was missed          */
#define ADAPT_REPORT_EVERY_S          10   /* print a policy line this often (seconds)           */


/* Live demo view (--demo): print the system mode and task states this often (seconds) */
#define DEMO_REPORT_EVERY_S           10


/* Recorded data (--data): one recorded value per simulated second
 * (hourly data, so one simulated second stands for one hour) */
#define DATA_MS_PER_VALUE           1000

/* Event mode (--events): after an alarm reading, Sensor, Processing and Communication keep their
 * normal periods for this many seconds, whatever the energy policy says */
#define ALERT_HOLD_S                  12

#endif
