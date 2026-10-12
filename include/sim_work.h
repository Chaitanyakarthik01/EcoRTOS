/* include/sim_work.h - configurable simulated CPU work */
#ifndef SIM_WORK_H
#define SIM_WORK_H

/*
 * Burns CPU for a number of loop iterations. 'volatile' stops the compiler
 * from optimising the loop away. The same iteration counts must be used for
 * every policy so that experiments stay comparable.
 */
static inline void simulate_cpu_work(unsigned long iterations)
{
    volatile unsigned long x = 0;

    for (unsigned long i = 0; i < iterations; i++)
    {
        x += i % 7;
    }

    (void)x;
}

#include <time.h>
#include <stdint.h>

/* CPU time consumed by the calling thread, in microseconds.
 * Each FreeRTOS task is a POSIX thread, and this clock advances only while
 * the thread is actually running, so time lost to preemption is excluded. */
static inline uint64_t thread_cpu_time_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)ts.tv_nsec / 1000ULL;
}

/* Burns exactly 'ms' milliseconds of this task's own CPU time. */
static inline void simulate_cpu_work_ms(uint32_t ms)
{
    uint64_t start  = thread_cpu_time_us();
    uint64_t target = (uint64_t)ms * 1000ULL;

    while ((thread_cpu_time_us() - start) < target)
    {
        /* busy wait: represents active CPU execution */
    }
}

#endif
