#include "lcd_task.h"
#include "task_test.h"
#include "lcd_i2c.h"
#include "cmsis_os2.h"

volatile uint32_t lcd_count = 0;

void LCDTask(void *argument)
{
    uint8_t page = 0;
    uint8_t refresh = 0;

    LCD_Init();

    for (;;)
    {
        lcd_count++;

        LCD_SetCursor(0, 0);

        switch (page)
        {
            case 0:
                LCD_SendString("SensorTask      ");
                LCD_SetCursor(1, 0);
                LCD_SendString("Count:          ");
                LCD_SetCursor(1, 7);
                LCD_SendNumber((int)sensor_count);
                break;

            case 1:
                LCD_SendString("KeypadTask      ");
                LCD_SetCursor(1, 0);
                LCD_SendString("Count:          ");
                LCD_SetCursor(1, 7);
                LCD_SendNumber((int)keypad_count);
                break;

            case 2:
                LCD_SendString("ControlTask     ");
                LCD_SetCursor(1, 0);
                LCD_SendString("Count:          ");
                LCD_SetCursor(1, 7);
                LCD_SendNumber((int)control_count);
                break;

            case 3:
                LCD_SendString("LCDTask         ");
                LCD_SetCursor(1, 0);
                LCD_SendString("Count:          ");
                LCD_SetCursor(1, 7);
                LCD_SendNumber((int)lcd_count);
                break;
        }

        refresh++;

        if (refresh >= 10)
        {
            refresh = 0;
            page = (page + 1) % 4;
        }

        osDelay(200);
    }
}




