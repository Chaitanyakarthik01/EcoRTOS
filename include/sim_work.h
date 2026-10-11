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

#endif
