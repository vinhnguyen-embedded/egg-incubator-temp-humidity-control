#include "control_task.h"
#include "task_test.h"
#include "cmsis_os2.h"

volatile uint32_t control_count = 0;

void ControlTask(void *argument)
{
    for (;;)
    {
        control_count++;
        osDelay(100);
    }
}


