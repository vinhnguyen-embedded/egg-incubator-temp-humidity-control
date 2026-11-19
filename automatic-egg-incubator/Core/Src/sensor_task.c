#include "sensor_task.h"
#include "task_test.h"
#include "cmsis_os2.h"

volatile uint32_t sensor_count = 0;

void SensorTask(void *argument)
{
    for (;;)
    {
        sensor_count++;
        osDelay(2000);
    }
}

	

