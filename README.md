# EcoRTOS

OS-level adaptive energy management for resource-constrained sensor nodes,
implemented as a simulation on the FreeRTOS POSIX port (no physical hardware).

## Status

- [x] M1 - FreeRTOS foundation: four periodic tasks, priorities, simulated CPU work
- [x] M2 - Sensor-node pipeline: Sensor -> Processing -> Communication via queues, diagnostic Logging
- [ ] M3 - Task monitoring
- [ ] M4 - Energy and battery model
- [ ] M5 - Energy-aware scheduler
- [ ] M6 - Adaptive energy policy
- [ ] M7 - Experimental evaluation
- [ ] M8 - Final system and report

## Environment

- Windows 10, WSL2, Ubuntu 24.04
- GCC 13.3, GNU Make 4.3
- FreeRTOS Kernel V11.3.1 with the POSIX/Linux port

## Build and run

    make
    ./build/ecortos

By default the Makefile expects the kernel at
`~/wsn-energy/FreeRTOS/FreeRTOS/Source`. Override it with
`make FREERTOS_DIR=/path/to/FreeRTOS-Kernel`.

## M1 tasks

| Task          | Period | Priority | Simulated work (iterations) |
|---------------|--------|----------|-----------------------------|
| Communication | 5 s    | 4        | 300000                      |
| Sensor        | 1 s    | 3        | 100000                      |
| Processing    | 2 s    | 2        | 400000                      |
| Logging       | 10 s   | 1        | 100000                      |

All values are defined in `include/app_config.h`. The work-iteration counts are
placeholders and will be calibrated in M3/M4. A 31 s execution trace is saved in
`docs/milestone_reports/m1_trace.txt`.

## M1 concepts

**Task.** A FreeRTOS task is an independent function with its own stack that
runs in an endless loop. The scheduler decides which task gets the CPU. The POSIX
port implements each task as a Linux thread, but only one runs at a time, so
scheduling is decided by FreeRTOS, not by Linux.

**Priority.** Each task has a priority number; a higher number means higher
priority. Among tasks that are ready to run, the scheduler always picks the
highest-priority one. In the trace, when all four tasks become ready together
(for example at 10000 ms), they run in the order Communication (4), Sensor (3),
Processing (2), Logging (1).

**Preemption.** With `configUSE_PREEMPTION = 1`, if a higher-priority task becomes
ready while a lower-priority task is running, the scheduler stops the lower one
immediately and switches to the higher one. The lower task resumes later.

**vTaskDelay() and periodic tasks.** `vTaskDelay(n)` moves the calling task to the
Blocked state for n ticks, so other tasks (or the idle task) can use the CPU.
It delays relative to when it is called, so the execution time of the loop body
adds to the period and the task drifts. The tasks here use `xTaskDelayUntil()`
(the current name of `vTaskDelayUntil()`), which wakes the task at fixed
intervals measured from the previous wake time, giving a drift-free period.

## Known timing note

Under WSL2 the simulated FreeRTOS clock runs slightly slower than real time.
This does not change task ratios or priorities. Energy is accounted in
simulated ticks, never wall-clock time. The exact ratio will be measured in M3.

## Repository layout

    src/          application and energy-management sources
    include/      headers and configuration (app_config.h, FreeRTOSConfig.h)
    experiments/  baseline, battery_aware, adaptive
    data/         CSV logs produced by experiments
    plots/        generated figures
    tests/        tests
    docs/         milestone reports and final report

## M2 sensor-node pipeline

Data flow:

    Sensor --[sensorQueue]--> Processing --[processedQueue]--> Communication
    Logging runs independently and reports queue fill levels.

| Task          | Period | Priority | What it does                                                     |
|---------------|--------|----------|------------------------------------------------------------------|
| Communication | 5 s    | 4        | Drains processedQueue, sends one batched simulated packet         |
| Sensor        | 1 s    | 3        | Creates a reading (seq, time, temperature, humidity), queues it   |
| Processing    | 2 s    | 2        | Drains sensorQueue, moving average, min/max, threshold alarm      |
| Logging       | 10 s   | 1        | Records uptime and queue occupancy                                |

Queues: sensorQueue holds 16 `SensorData` records and processedQueue holds 8
`ProcessedData` summaries (set in `include/app_config.h`).

Design notes:

- Tasks never block on queues. A producer that finds a queue full drops the item
  and counts it; a consumer drains whatever is waiting at its own period.
- Processing wakes on its own 2 s period instead of waiting on the queue, so its
  rate is controlled by the scheduler and can later be changed by the energy manager.
- The moving average covers the last 5 samples (PROCESSING_AVG_WINDOW), so it can
  lag behind the batch minimum and maximum.
- The alarm threshold is 26.5 C (ALARM_TEMPERATURE_C).
- Sensor values are deterministic (a repeating 10-sample pattern), so every
  policy later sees the same workload.
- Each job does one fixed block of simulated CPU work; costs are placeholders
  until the energy model is calibrated.

A 32 s trace is saved in `docs/milestone_reports/m2_trace.txt`. It shows
contiguous sequence numbers across packets (no lost samples) and no queue overflow.
