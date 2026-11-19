#include "keypad_task.h"
#include "task_test.h"
#include "cmsis_os2.h"

volatile uint32_t keypad_count = 0;

void KeypadTask(void *argument)
{
    for (;;)
    {
        keypad_count++;
        osDelay(40);
    }
}


