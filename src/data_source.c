/* src/data_source.c - replays recorded real (modelled) values */
#include <stdio.h>
#include "app_config.h"
#include "data_source.h"

#define DATA_MAX_VALUES 20000

static float    values[DATA_MAX_VALUES];
static unsigned count = 0;

int DataSource_Load(const char *path, unsigned offset)
{
    FILE    *f = fopen(path, "r");
    unsigned skipped = 0;
    float    v;

    if (f == NULL)
    {
        return -1;
    }

    count = 0;
    while (fscanf(f, "%f", &v) == 1)
    {
        if (skipped < offset)
        {
            skipped++;
            continue;
        }
        if (count >= DATA_MAX_VALUES)
        {
            break;
        }
        values[count++] = v;
    }

    fclose(f);
    return (int)count;
}

int DataSource_Active(void)
{
    return count > 0;
}

float DataSource_At(uint32_t timeMs)
{
    return values[(timeMs / DATA_MS_PER_VALUE) % count];
}
