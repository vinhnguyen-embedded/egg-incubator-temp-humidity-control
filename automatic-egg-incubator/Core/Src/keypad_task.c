#include "keypad_task.h"
#include "app_tasks.h"
#include "key_pad.h"
#include "cmsis_os2.h"

void KeypadTask(void *argument)
{
    char key;

    for (;;)
    {
        // 1. Read key from keypad.
        key = Keypad_GetKey();

        // 2. Check key
        if (key != '\0')
        {
            // 3. if have key event update to queue.
            osMessageQueuePut(
                KeyQueueHandle,
                &key,
                0,
                0
            );
        }

        // 4. wait for next duty.
        osDelay(40);
    }
}

