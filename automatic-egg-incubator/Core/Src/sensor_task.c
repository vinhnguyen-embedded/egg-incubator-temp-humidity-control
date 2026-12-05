#include "sensor_task.h"
#include "app_tasks.h"
#include "sht_30.h"
#include "cmsis_os2.h"

void SensorTask(void *argument)
{
    sht30_data sensor_value;
    sht30_status result;

    for (;;)
    {
        // 1. read data from sht30
        result = SHT30_Receive(&sensor_value);

        // 2. take mutex
        if (osMutexAcquire(MutexDataHandle, osWaitForever) == osOK)
        {
            if (result == SHT_OK)
            {
                // 3. if read complete update data
                data.temperature = sensor_value.temperature;
                data.humidity = sensor_value.humidity;
                data.sensor_valid = true;
                data.last_update_tick = osKernelGetTickCount();
            }
            else
            {
                // 4. update error if cannot read
                data.sensor_valid = false;
            }

            // 5. Free Mutex
            osMutexRelease(MutexDataHandle);
        }

        // 6. Delay for next duty
        osDelay(2000);
    }
}
