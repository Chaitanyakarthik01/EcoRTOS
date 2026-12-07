# EcoRTOS

OS-level adaptive energy management for resource-constrained sensor nodes,
implemented as a simulation on the FreeRTOS POSIX port (no physical hardware).

## Overview

EcoRTOS asks whether an operating-system scheduler can make a battery-powered sensor node
last longer by adapting how often its tasks run. It is a simulation on the FreeRTOS POSIX
port: a four-task sensor node (Sensor, Processing, Communication, Logging) with a monitoring
layer, an activity-based energy model and a simulated battery. Three policies are compared
on the same workload: a fixed baseline, a battery-aware policy and an adaptive
energy-utility policy. Energy is in abstract simulation units; the results are not
measurements of a physical device.

Results at a glance (simulated battery of 10000 units):

| Policy        | Battery lifetime | Energy saved in the first 300 s | Deadline misses |
|---------------|------------------|---------------------------------|-----------------|
| baseline      | 303 s            | 0%                              | 0               |
| battery_aware | 334 s (+10%)     | 7.4%                            | 0               |
| adaptive      | 367 s (+21%)     | 16.0%                           | 0               |

The longer life is paid for with less work (fewer jobs, less frequent communication);
see the M6 and M7 sections below for the full tables.

## Quick start

    # 1. Get the FreeRTOS kernel (V11.3.1) and tell make where it is
    git clone --depth 1 --branch V11.3.1 https://github.com/FreeRTOS/FreeRTOS-Kernel.git ../FreeRTOS-Kernel
    export FREERTOS_DIR=$PWD/../FreeRTOS-Kernel

    # 2. Build and run the three-minute demonstration
    make
    ./demo.sh

    # 3. Reproduce the full experiments (about 6 minutes of real time each)
    ./build/ecortos --policy baseline      --csv data/baseline.csv      > experiments/baseline/baseline_run.txt
    ./build/ecortos --policy battery_aware --csv data/battery_aware.csv > experiments/battery_aware/battery_aware_run.txt
    ./build/ecortos --policy adaptive      --csv data/adaptive.csv      > experiments/adaptive/adaptive_run.txt
    python3 experiments/analyze.py

Needs Linux (tested on Ubuntu 24.04 under WSL2), GCC, Make, and Python 3 with pandas and
matplotlib for the analysis script.

## Status

- [x] M1 - FreeRTOS foundation: four periodic tasks, priorities, simulated CPU work
- [x] M2 - Sensor-node pipeline: Sensor -> Processing -> Communication via queues, diagnostic Logging
- [x] M3 - Task monitoring: TaskInfo records, measured runtime, CPU utilization, status report
- [x] M4 - Energy and battery model: activity-based energy, simulated battery, four energy states, baseline experiment
- [x] M5 - Energy-aware scheduler: energy manager with a battery-aware policy
- [x] M6 - Adaptive energy policy: pressure from battery, CPU load and deadlines; utility-based slowing (event-aware sampling to follow)
- [x] M7 - Experimental evaluation: three policies compared on the same workload, tables and plots
- [x] M8 - Final system, demonstration and report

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

| Task          | Period | Priority | Simulated work per job (M3 onward) |
|---------------|--------|----------|------------------------------------|
| Communication | 5 s    | 4        | 150 ms CPU time                    |
| Sensor        | 1 s    | 3        | 20 ms CPU time                     |
| Processing    | 2 s    | 2        | 80 ms CPU time                     |
| Logging       | 10 s   | 1        | 80 ms CPU time                     |

All values are defined in `include/app_config.h`. In M1 the work was a loop with
placeholder iteration counts; since M3 each cost is stated in milliseconds of CPU
time (see the M3 section). A 31 s trace of the M1 version is saved in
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
This does not change task ratios or priorities. The ratio was measured in M3: simulated
time ran at about 0.87 to 0.92 of real time. The M4 energy model will be built so
that its results do not depend on this ratio.

## Repository layout

    src/          application and energy-management sources
    include/      headers and configuration (app_config.h, FreeRTOSConfig.h)
    experiments/  console output of each run, and analyze.py (tables and charts)
    data/         CSV logs produced by experiments
    plots/        generated figures
    tests/        repeatability.sh (repeatability check)
    docs/         milestone traces and the final report
    demo.sh       three-minute demonstration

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

## M3 task monitoring

Each task records its own execution data in a `TaskInfo` structure (name, period,
deadline, criticality, executions, deadline misses, total runtime, current period,
enabled flag). A Monitor task (priority 5) prints a status report every 5 s.

How execution time is measured:

- **Runtime per job.** Each task calls `TaskMonitor_JobBegin()` and `TaskMonitor_JobEnd()`
  around one job. The monitor reads `clock_gettime(CLOCK_THREAD_CPUTIME_ID)`. Every
  FreeRTOS task is a POSIX thread, and this clock advances only while that thread is
  running, so time lost to preemption is not counted. In a test, a task that burned
  50 ms of CPU measured 50.0 ms even though 71 ms of wall time passed, because a
  higher-priority task preempted it.
- **Simulated job cost.** `simulate_cpu_work_ms(ms)` busy-waits until the calling thread
  has used that much CPU time. The costs live in `include/app_config.h`:
  Sensor 20 ms, Processing 80 ms, Communication 150 ms, Logging 80 ms. These give a
  nominal load of 2% + 4% + 3% + 0.8% = 9.8% when both times are simulated.
- **CPU utilization.** Total job runtime divided by real elapsed time
  (`CLOCK_MONOTONIC`) since monitoring began. Both numbers are real time, so the
  ratio is not distorted by the simulated clock running slower than real time.
- **Deadline misses.** The deadline equals the period. A miss is recorded when
  `xTaskDelayUntil()` reports that the wake-up time had already passed.
- **Clock ratio.** The report also prints simulated time divided by real time. In
  our runs it was between 0.87 and 0.92.

Criticality values (1 to 5): Sensor 5, Communication 5, Processing 3, Logging 1.

Example report from `docs/milestone_reports/m3_trace.txt`:

    ===== SYSTEM STATUS @ 25000 ms =====
    Task             Period   Jobs AvgRun(ms)  Misses   CPU(%)
    Sensor           1000 ms     25       20.1       0     1.75
    Processing       2000 ms     13       80.1       0     3.63
    Communication    5000 ms      5      120.0       0     2.09
    Logging         10000 ms      3       80.0       0     0.84
    Total CPU (4 tasks): 8.31 %   simulated/real clock ratio: 0.872

Known limitations:

- Average runtime counts empty wake-ups (for example Communication at time 0, which
  finds nothing to send), so it approaches the true cost slowly. Total runtime and
  CPU utilization are not affected.
- The Monitor task's own CPU use is not included in the totals.
- Runtimes are CPU time on the host machine, so absolute CPU figures depend on the
  host. The configured costs are what make runs comparable.

## M4 energy model and baseline experiment

Energy is simulated in abstract units (power in units per second, energy = power x
time). The numbers are not claims about a real processor. All values are set in
`include/app_config.h`.

| Parameter          | Value | Meaning                                         |
|--------------------|-------|-------------------------------------------------|
| CPU_ACTIVE_POWER   | 100   | CPU while running a job                         |
| CPU_IDLE_POWER     | 20    | CPU while idle, drawn all the time              |
| SENSOR_POWER       | 30    | extra, while the sensor is sampling             |
| RADIO_POWER        | 150   | extra, while the radio is transmitting          |
| LOGGING_POWER      | 20    | extra, while a log record is written            |
| BATTERY_CAPACITY   | 10000 | energy units in a full battery                  |

Where the values come from: the power values and the energy-state thresholds are
those given in the project handout. The battery capacity (10000 units) and the
2-point hysteresis are my own choices; the capacity was picked so that the
baseline drains the battery in about five minutes and passes through all four
energy states. Running the CPU costs several times more than letting it idle
(100 versus 20), which is the reason a task that runs less often saves energy.
The radio is the most expensive part (150), reflecting the usual ordering on
sensor nodes where transmitting costs more than computing.

How energy is charged:

- Idle energy: CPU_IDLE_POWER x elapsed simulated time (ticks), charged all the time.
- Job energy: (CPU_ACTIVE_POWER - CPU_IDLE_POWER + device power) x the job's
  declared cost, charged when a task finishes its work. A wake-up that finds
  nothing to do costs nothing.

| Task          | Declared cost | Extra power (units/s) | Energy per job | Per second |
|---------------|---------------|-----------------------|----------------|------------|
| Sensor        | 20 ms         | 80 + 30 = 110         | 2.2            | 2.2        |
| Processing    | 80 ms         | 80                    | 6.4            | 3.2        |
| Communication | 150 ms        | 80 + 150 = 230        | 34.5           | 6.9        |
| Logging       | 80 ms         | 80 + 20 = 100         | 8.0            | 0.8        |

With 20 units/s of idle power, the baseline averages about 33.1 units/s. The
radio is only 3% of CPU time but about 21% of all energy.

Battery: Battery_new = Battery_old - energy consumed; the percentage is the
remaining units divided by the capacity. Energy is computed from declared costs
and simulated ticks, not from measured CPU time, so results are identical from
run to run and do not depend on the speed of the host computer.

Energy states (with a 2-point hysteresis):

| State         | Battery level | Intent                            |
|---------------|---------------|-----------------------------------|
| NORMAL        | above 60%     | normal operation                  |
| ENERGY SAVING | 30 to 60%     | reduce low-priority activity      |
| LOW POWER     | 10 to 30%     | aggressive savings                |
| CRITICAL      | below 10%     | preserve essential functions      |

A worse state is entered immediately. A better state is entered only when the
battery is more than 2 points above the threshold, so the mode does not flip
back and forth near a boundary.

Running an experiment:

    make
    ./build/ecortos --csv data/baseline.csv > experiments/baseline/baseline_run.txt

Options: `--csv file` writes one row per simulated second; `--duration seconds`
sets a maximum length. Without `--duration` the run ends when the battery is
depleted. The CSV columns are time_s, battery_pct, energy_consumed, mode and the
job counts, deadline misses and total CPU percentage.

Baseline result (fixed priorities and periods, no adaptation):

| Measure               | Value                                         |
|-----------------------|-----------------------------------------------|
| Battery lifetime      | 303 s simulated                               |
| Energy consumed       | 10017.4 units (the last job crosses zero)     |
| Entered ENERGY SAVING | 121 s (59.91%)                                |
| Entered LOW POWER     | 212 s (29.90%)                                |
| Entered CRITICAL      | 273 s (9.76%)                                 |
| Jobs S / P / C / L    | 303 / 152 / 60 / 31                           |
| Deadline misses       | 0                                             |
| Average CPU           | 8.50%                                         |

Data: `data/baseline.csv`; console output: `experiments/baseline/baseline_run.txt`.

Limitations:

- A Processing job costs the same whatever the batch size.
- The monitor and the experiment logger are not charged to the energy model.
- The battery never recharges; the units are not mAh.

## M5 energy-aware scheduling

An energy manager task checks the energy state once per second. When the state
changes, it applies the policy for the new state. The policy is selected with
`--policy`: `baseline` (the default) leaves the tasks unchanged, and
`battery_aware` starts the energy manager.

Mechanism (as the handout asks to document): the manager changes the period of
each task, or disables it, through the task monitor (`TaskMonitor_SetPeriod` and
`TaskMonitor_SetEnabled`). A task uses its new period at its next wake-up. A
disabled task sleeps and checks every 100 ms whether it has been enabled again.
Task priorities are not changed.

Policy (period of each task in each energy state):

| Energy state  | Battery   | Sensor | Processing | Communication | Logging  |
|---------------|-----------|--------|------------|---------------|----------|
| NORMAL        | above 60% | 1 s    | 2 s        | 5 s           | 10 s     |
| ENERGY SAVING | 30 to 60% | 1 s    | 3 s        | 5 s           | 20 s     |
| LOW POWER     | 10 to 30% | 2 s    | 5 s        | 10 s          | disabled |
| CRITICAL      | below 10% | 5 s    | 10 s       | 10 s          | disabled |

The values follow the project handout. The handout leaves "reduced" Processing and
"essential only" Communication in the CRITICAL state open; the 10 s periods for both
are my own decision. The policy table is in `src/energy_manager.c`.

Running the experiment:

    ./build/ecortos --policy battery_aware --csv data/battery_aware.csv > experiments/battery_aware/battery_aware_run.txt

Result (same battery, same workload, same energy model):

| Measure                    | Baseline         | Battery-aware    |
|----------------------------|------------------|------------------|
| Battery lifetime           | 303 s            | 334 s (+10%)     |
| Entered ENERGY SAVING      | 121 s            | 121 s            |
| Entered LOW POWER          | 212 s            | 216 s            |
| Entered CRITICAL           | 273 s            | 293 s            |
| Jobs S / P / C / L         | 303/152/60/31    | 263/113/55/18    |
| Deadline misses            | 0                | 0                |
| Average CPU                | 8.50%            | 6.42%            |

Observations:

- The lifetime gain agrees with the prediction from the energy model (about 330 s).
- The gain comes with less work: 18% fewer jobs overall (Sensor -13%, Processing -26%,
  Communication -8%, Logging -42%). Lifetime must always be reported together with the
  work done.
- Idle power (20 units/s) is drawn in every state and no policy can reduce it, so most
  of the energy in the model cannot be saved by scheduling alone.

Limitations:

- The energy manager's own CPU use is not charged to the energy model.
- The policy table is fixed and has not been tuned. Only one run per policy so far.
- Disabling and changing periods are the only mechanisms; priorities are unchanged.

Data: `data/battery_aware.csv`; console output:
`experiments/battery_aware/battery_aware_run.txt`.

## M6 adaptive energy policy

The adaptive policy (`--policy adaptive`) decides from more than the battery level.
Once per second it combines five things: battery level, task criticality, estimated
energy cost, CPU utilization and deadline misses.

Step 1 - energy pressure, from 0 (relaxed) to 1 (severe):

    battery term  = (100 - battery percent) / 100
    CPU term      = how far the CPU load is above 60% (0 below 60%)
    deadline term = 0.25 if a deadline was missed since the last check
    pressure      = max(battery term, CPU term) + deadline term, limited to 0..1

Step 2 - task utility, as defined in the handout:

    utility    = criticality / energy per job
    importance = utility / best utility      (1 = most worth keeping)

| Task          | Criticality | Energy per job | Utility | Importance |
|---------------|-------------|----------------|---------|------------|
| Sensor        | 5           | 2.2            | 2.27    | 1.00       |
| Processing    | 3           | 6.4            | 0.47    | 0.21       |
| Communication | 5           | 34.5           | 0.14    | 0.06       |
| Logging       | 1           | 8.0            | 0.12    | 0.05       |

Step 3 - slow each task in proportion to how little it is worth:

    period = nominal period x (1 + (4 - 1) x pressure x (1 - importance))

The task with the best utility (the Sensor) always keeps its nominal period. A task
whose criticality is 1 (Logging) is switched off once the pressure reaches 0.5. The
settings (`ADAPT_*`) are in `include/app_config.h`; the logic is in
`src/adaptive_policy.c`.

Running the experiment:

    ./build/ecortos --policy adaptive --csv data/adaptive.csv > experiments/adaptive/adaptive_run.txt

Result (same battery, workload and energy model for all three policies):

| Measure                 | Baseline      | Battery-aware | Adaptive      |
|-------------------------|---------------|---------------|---------------|
| Battery lifetime        | 303 s         | 334 s (+10%)  | 367 s (+21%)  |
| Entered ENERGY SAVING   | 121 s         | 121 s         | 135 s         |
| Entered LOW POWER       | 212 s         | 216 s         | 248 s         |
| Entered CRITICAL        | 273 s         | 293 s         | 327 s         |
| Jobs S / P / C / L      | 303/152/60/31 | 263/113/55/18 | 367/93/34/12  |
| All jobs                | 546           | 449           | 506           |
| Deadline misses         | 0             | 0             | 0             |
| Average CPU             | 8.50%         | 6.42%         | 5.10%         |

Observations:

- The adaptive policy lasts longest (+21% over the baseline, about +10% over the
  battery-aware policy) and does more jobs overall than the battery-aware policy.
- It keeps sensing at full speed and gives up Communication (-43% packets),
  Processing (-39%) and Logging (-61%) compared with the baseline.
- The lifetime and job counts agreed with a calculation from the energy model made
  before the run (368 s, 368 / 92 / 34 / 11 jobs).

Limitations:

- Data is sent less often (about every 18 s near the end instead of every 5 s). The
  delay this causes has not been measured yet.
- The radio has a low utility because it is expensive per job, so it is slowed even
  though its criticality is 5; it is never switched off.
- The CPU term and the deadline term were not active in this workload (CPU load
  5 to 8%, no missed deadlines); only the battery term drove the decisions.
- The parameters (maximum slowdown 4, switch-off pressure 0.5) are not tuned. One
  run per policy so far.

Data: `data/adaptive.csv`; console output: `experiments/adaptive/adaptive_run.txt`.

## M7 evaluation

All three policies run the same workload on the same battery and energy model.
`python3 experiments/analyze.py` reads `data/baseline.csv`, `data/battery_aware.csv`
and `data/adaptive.csv` and writes the tables below to `data/summary_same_duration.csv`
and `data/summary_full_run.csv`, and the charts to `plots/`.

Every run ends with an empty battery, so the total energy of a whole run is the same
for every policy. Energy savings are therefore measured over the same duration
(the first 300 s of each run); lifetime and total work are measured over the whole run.

Same duration (first 300 s):

| Measure                       | Baseline | Battery-aware | Adaptive |
|-------------------------------|----------|---------------|----------|
| Energy consumed (units)       | 9895.5   | 9166.5        | 8315.8   |
| Energy saving vs baseline     | 0%       | 7.4%          | 16.0%    |
| Battery remaining             | 1.05%    | 8.33%         | 16.84%   |
| Sensor jobs                   | 300      | 257           | 300      |
| Processing jobs               | 150      | 109           | 82       |
| Communications                | 59       | 51            | 30       |
| Logging jobs                  | 30       | 18            | 12       |
| All jobs                      | 539      | 435           | 424      |
| Deadline misses (rate)        | 0 (0%)   | 0 (0%)        | 0 (0%)   |
| CPU utilization, model        | 9.75%    | 7.65%         | 6.01%    |
| CPU utilization, measured     | 8.45%    | 6.84%         | 5.39%    |

Whole run (until the battery is empty):

| Measure                       | Baseline | Battery-aware | Adaptive |
|-------------------------------|----------|---------------|----------|
| Battery lifetime              | 303 s    | 334 s (+10%)  | 367 s (+21%) |
| Energy consumed (units)       | 10017.4  | 10023.3       | 10011.6  |
| Sensor jobs                   | 303      | 263           | 367      |
| Processing jobs               | 152      | 113           | 93       |
| Communications                | 60       | 55            | 34       |
| Logging jobs                  | 31       | 18            | 12       |
| All jobs                      | 546      | 449           | 506      |
| Deadline misses (rate)        | 0 (0%)   | 0 (0%)        | 0 (0%)   |
| CPU utilization, model        | 9.80%    | 7.18%         | 5.68%    |
| CPU utilization, measured     | 8.50%    | 6.42%         | 5.10%    |

CPU utilization is shown two ways. The model value is computed from the declared job
costs and simulated time, so it does not depend on the computer; it is the one used
for comparison. The measured value divides the CPU time actually used by real elapsed
time. It is about 0.87 to 0.90 times the model value because the simulated clock runs
slower than real time, by a slightly different amount in each run, so differences of
less than about 0.5 points between runs are noise.

Charts: `plots/battery.png` (battery level over time), `plots/energy.png` (cumulative
energy), `plots/cpu.png` (CPU utilization from the job costs and simulated time), `plots/deadlines.png` (deadline misses)
and `plots/jobs.png` (jobs completed per task).

![Battery level over time](plots/battery.png)
![Jobs completed per task](plots/jobs.png)

Observations:

- Over the same 300 s the adaptive policy used 16.0% less energy than the baseline
  and the battery-aware policy 7.4% less. The adaptive node still had 16.84% of
  its battery left, the baseline 1.05%.
- Over the whole run the adaptive policy lasts 21% longer than the baseline and
  completes 506 jobs against 546, including more sensor readings (367 against 303).
  At the 300 s mark it has done fewer jobs than the other two, but it keeps running.
- No deadline was missed under any policy, and the CPU load stays low (at most 9.8%).
- Only the active part of the energy can be saved: idle power (20 units/s) is about
  60% of the baseline's energy and is the same for every policy.

Limitations:

- One synthetic, deterministic workload and one run per policy. Repeating a run to
  confirm identical numbers has not been done yet.
- The delay that less frequent communication adds to data delivery is not measured.
- The adaptive policy and the job comparison use the same criticality values, so the
  comparison does not judge whether those values are right.
- The policy parameters are not tuned.

## M8 demonstration

`./demo.sh` runs a complete demonstration in about three minutes. It shows the simulated
battery draining while the battery-aware policy moves the system through its energy modes
(NORMAL, ENERGY SAVING, LOW POWER, CRITICAL), with the state of every task at each mode.
It then runs the baseline and the adaptive policy on the same battery and compares the
three. It uses a small battery (1500 units by default) so that it is quick:

    ./demo.sh            # battery of 1500 units
    ./demo.sh 3000       # a different battery size

Program options:

    ./build/ecortos [--policy baseline|battery_aware|adaptive] [--battery units]
                    [--csv file.csv] [--duration seconds] [--demo]

`--battery units` overrides the battery size in `include/app_config.h` for one run, and
`--demo` prints the live system view (every line starts with `DEMO `).

Example demo result (battery of 1500 units, same workload for every policy):

| Policy        | Lifetime | Jobs S / P / C / L | Deadline misses |
|---------------|----------|--------------------|-----------------|
| baseline      | 46 s     | 46 / 23 / 9 / 5    | 0               |
| battery_aware | 50 s (+9%)  | 40 / 18 / 8 / 3 | 0               |
| adaptive      | 55 s (+20%) | 55 / 15 / 5 / 3 | 0               |

The ordering and the size of the gains agree with the full-size experiments (10000 units:
+10% and +21%), so the short demo is a fair stand-in for the six-minute runs.

## Validation

`tests/repeatability.sh` runs each policy several times on the same battery and compares
lifetime and job counts. The workload (a fixed formula) and the energy model (declared
job costs and simulated time) are deterministic, so repeated runs should agree.

    tests/repeatability.sh 600 3      # battery of 600 units, 3 runs per policy

Result (3 runs per policy, battery of 600 units): every policy gave identical results.

| Policy        | Lifetime in each of the 3 runs | Jobs S / P / C / L | Result    |
|---------------|--------------------------------|--------------------|-----------|
| baseline      | 19.0, 19.0, 19.0 s             | 19 / 10 / 3 / 2    | identical |
| battery_aware | 20.0, 20.0, 20.0 s             | 17 / 8 / 3 / 2     | identical |
| adaptive      | 22.0, 22.0, 22.0 s             | 22 / 7 / 2 / 2     | identical |

Limits of this check: three runs per policy, a small battery, and lifetime compared to
the second. The full-size runs (10000 units) were not repeated.

Other checks made during development: the energy model's hand calculation predicted the
lifetime of each full run within about 1 s (302, 334 and 368 s predicted; 303, 334 and
367 s measured), and no policy missed a deadline in any run.

## Recorded data (real, modelled values)

Air-quality values for three cities were downloaded once from the Open-Meteo Air Quality API
and saved in `data/real/`: hourly PM2.5 (fine dust, ug/m3) for Delhi, Hyderabad and
Reykjavik, 92 days from 2 September to 2 December 2026 (2208 values each).

| City      | Average | Highest | Hours above 35.5 ug/m3 |
|-----------|---------|---------|------------------------|
| Delhi     | 84.5    | 282.2   | 87%                    |
| Hyderabad | 30.9    | 82.0    | 37%                    |
| Reykjavik | 2.4     | 7.9     | 0%                     |

These are modelled values from an atmospheric model (the Copernicus Atmosphere Monitoring
Service, CAMS, accessed through Open-Meteo), not measurements from a sensor at each
location. The global model is coarse (about 45 km, a few hours apart), so fine detail within
a few hours is smoothed. Data credit: Open-Meteo.com Air Quality API, based on CAMS
information; used here for a non-commercial study. 35.5 ug/m3 is the level at which the US
air quality index starts to call PM2.5 unhealthy for sensitive groups; the alarm here uses
hourly values, so it is an approximation of that scale.

Preparing the data and replaying it:

    python3 experiments/prepare_data.py data/real/delhi_raw.csv data/real/delhi_pm25.txt
    ./build/ecortos --policy baseline --data data/real/delhi_pm25.txt --alarm 35.5

How the replay works: one recorded value per simulated second (the data is hourly, so one
second stands for one hour). The Sensor reads the value for the current simulated time, not
the next value in the list, so a policy that samples less often skips hours of data and can
miss short events. `--offset n` skips the first n values, and `--alarm value` sets the alarm
limit. The end-of-run summary shows how many alarm-level readings the node actually saw.

## Alarm episodes and event mode

With recorded data, an alarm episode is a run of consecutive readings above the alarm limit
(`--alarm value`). The end-of-run summary now reports:

- `Alarm readings`: readings above the limit that the node took.
- `Alarm episodes`: separate episodes that the node saw. A node that reads less often can
  miss short episodes completely.
- `Episodes alerted`: episodes whose first alarm has left the node in a packet.
- `Alert delay`: average and longest time from the start of an episode (the first alarm
  reading) to the packet carrying it. One simulated second stands for one hour of data.

Event mode (`--events`) can be added to the battery-aware and adaptive policies. After an
alarm reading, the Sensor, Processing and Communication tasks keep their normal periods for
`ALERT_HOLD_S` seconds (12), whatever the energy policy says; then the energy-saving schedule
resumes. It spends more energy during alarms, so the battery lasts a shorter time.

Limitation: a task picks up a new period only at its next wake-up, so event mode cannot wake
a task that is in the middle of a long sleep.

    ./build/ecortos --policy adaptive --events --data data/real/delhi_pm25.txt --alarm 50

## Recorded-data scenarios

The three policies, and the two energy-aware ones again with event mode (`--events`), were run
on recorded PM2.5 data from three cities with an alarm limit of 50 ug/m3 (the start of the
"poor" band of the European hourly air quality scale), a 10000-unit battery, and one data
value per simulated second (one hour of data). 13 runs in all: `experiments/run_scenarios.sh`
runs them (four at a time; a check showed the results are identical to running them one by one),
and `python3 experiments/analyze_scenarios.py` makes the tables and the charts
`plots/scenario_lifetime.png`, `plots/scenario_delay.png` and `plots/scenario_tradeoff.png`.
An episode is a run of consecutive readings above the limit; the alert delay is the time from
the first alarm reading of an episode to the packet that carries it (simulated seconds, so
1 s is 1 hour of data).

Calm: Reykjavik (no alarms)

| Policy | Lifetime (s) | Jobs S / P / C / L | Misses | Episodes in data / seen / alerted | Alert delay avg / longest (s) | Energy saved in first 300 s |
|---|---|---|---|---|---|---|
| Baseline | 303 | 303 / 152 / 60 / 31 | 0 | 0 / 0 / 0 | 0 / 0 | 0% |
| Battery-aware | 334 | 263 / 113 / 55 / 18 | 0 | 0 / 0 / 0 | 0 / 0 | 7.4% |
| Adaptive | 367 | 367 / 93 / 34 / 12 | 0 | 0 / 0 / 0 | 0 / 0 | 16.0% |

Frequent episodes: Delhi, from the start of the data

| Policy | Lifetime (s) | Jobs S / P / C / L | Misses | Episodes in data / seen / alerted | Alert delay avg / longest (s) | Energy saved in first 300 s |
|---|---|---|---|---|---|---|
| Baseline | 303 | 303 / 152 / 60 / 31 | 0 | 11 / 11 / 10 | 4.3 / 6.1 | 0% |
| Battery-aware | 334 | 263 / 113 / 55 / 18 | 0 | 13 / 12 / 11 | 5.4 / 16.1 | 7.4% |
| Battery-aware + events | 321 | 277 / 138 / 57 / 18 | 0 | 12 / 12 / 12 | 4.3 / 6.1 | 5.1% |
| Adaptive | 367 | 367 / 93 / 34 / 12 | 0 | 14 / 14 / 14 | 6.7 / 16.7 | 16.0% |
| Adaptive + events | 327 | 327 / 135 / 53 / 11 | 0 | 13 / 13 / 13 | 4 / 7.7 | 7.1% |

Occasional episodes: Hyderabad, from value 1728 (13 November)

| Policy | Lifetime (s) | Jobs S / P / C / L | Misses | Episodes in data / seen / alerted | Alert delay avg / longest (s) | Energy saved in first 300 s |
|---|---|---|---|---|---|---|
| Baseline | 303 | 303 / 152 / 60 / 31 | 0 | 10 / 10 / 10 | 4 / 6.1 | 0% |
| Battery-aware | 334 | 263 / 113 / 55 / 18 | 0 | 10 / 10 / 10 | 4.5 / 10 | 7.4% |
| Battery-aware + events | 322 | 272 / 134 / 57 / 18 | 0 | 10 / 10 / 10 | 3.4 / 5.1 | 4.6% |
| Adaptive | 367 | 367 / 93 / 34 / 12 | 0 | 12 / 12 / 10 | 9.2 / 16.1 | 16.0% |
| Adaptive + events | 331 | 331 / 128 / 51 / 11 | 0 | 10 / 10 / 10 | 4.9 / 7.6 | 6.8% |

Observations:

- Calm scenario: the lifetimes (303, 334 and 367 s) are exactly those of the synthetic
  workload, so the data values do not change the energy model; only alarms can make the
  policies behave differently.
- Saving energy delays alerts. The adaptive policy lives longest but alerts slowest, and its
  longest delay is about 16 hours of data time in both cities.
- Event mode brings the delay back close to the baseline. For the adaptive policy it cuts the
  average delay by about 40% in Delhi and 47% in Hyderabad and the longest delay by about half,
  and it shortens the battery life by about 10% (it still beats the baseline). For the
  battery-aware policy it cuts the longest delay by 49 to 62% for about 4% less life.
- No deadline was missed in any run (see the Misses column).

Limitations: the data is modelled (archived CAMS forecasts), at 3-hourly steps and about 45 km
for these cities; one run per case; the new period of a task is applied at its next wake-up, so
event mode cannot wake a task that is in a long sleep; the alarm limit and the 12 s hold are not
tuned. Differences of about 1 s in alert delay depend on how an alarm lines up with the next
transmission slot and should not be over-read.

Data credit: Open-Meteo.com Air Quality API, based on Copernicus Atmosphere Monitoring Service
(CAMS) information.
