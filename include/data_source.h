/* include/data_source.h - replays recorded real (modelled) values instead of the fixed formula */
#ifndef DATA_SOURCE_H
#define DATA_SOURCE_H

#include <stdint.h>

/* Reads one value per line from a text file, skipping the first 'offset' values.
 * Returns the number of values loaded (0 or less on error). */
int DataSource_Load(const char *path, unsigned offset);

/* 1 when a data file was loaded */
int DataSource_Active(void);

/* The value for a given simulated time: one value per DATA_MS_PER_VALUE of simulated time,
 * starting with the first loaded value. Wraps around if the run is longer than the data.
 * A task that samples less often therefore skips values, and can miss short events. */
float DataSource_At(uint32_t timeMs);

#endif
