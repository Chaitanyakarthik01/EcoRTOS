#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

static void Tick(void *p)
{
    (void)p;
    for (;;) {
        printf("tick=%lu\n", (unsigned long)xTaskGetTickCount());
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);   /* line-buffered, so output survives Ctrl+C or pipes */

    if (xTaskCreate(Tick, "Tick", configMINIMAL_STACK_SIZE, NULL, 1, NULL) != pdPASS) {
        printf("task create failed\n");
        return 1;
    }
    vTaskStartScheduler();
    return 0;
}
