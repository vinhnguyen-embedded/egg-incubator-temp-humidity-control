#include "key_pad.h"

// * private function *

// Input 0,1,2,3 for check row 1,2,3,4
static void Keypad_SetRow(uint8_t row)
{	
		//write port
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
		HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
		if(row == 0) HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
		if(row == 1) HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
		if(row == 2) HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);
		if(row == 3) HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);

}
// input of this function below is 0,1,2 present for comlumn 1,2,3
static uint8_t Keypad_Debounce(uint8_t col)
{
    GPIO_TypeDef *colPort[3] = {GPIOA, GPIOA, GPIOB};
    uint16_t colPin[3] = {GPIO_PIN_6, GPIO_PIN_7, GPIO_PIN_0};

    if (col >= 3)
        return 0;

    // Ki?m tra l?n d?u: có nh?n phím không?
    if (HAL_GPIO_ReadPin(colPort[col], colPin[col]) == GPIO_PIN_RESET)
    {
        // Ch?ng d?i 10ms
        HAL_Delay(10);

        // Ki?m tra l?n th? hai
        if (HAL_GPIO_ReadPin(colPort[col], colPin[col]) == GPIO_PIN_RESET)
        {
            // Ch? ngu?i dùng nh? phím
            while (HAL_GPIO_ReadPin(colPort[col], colPin[col]) == GPIO_PIN_RESET)
            {
                HAL_Delay(10);
            }

            return 1;
        }
    }

    return 0;
}


// ** public function

char Keypad_GetKey(void)
{
    static const char keyMap[4][3] = {
        {'1', '2', '3'},
        {'4', '5', '6'},
        {'7', '8', '9'},
        {'*', '0', '#'}
    };

    for (uint8_t row = 0; row < 4; row++)
    {
        Keypad_SetRow(row);

        for (uint8_t col = 0; col < 3; col++)
        {
            if (Keypad_Debounce(col))
            {
                // Get all column to HIGH level
                Keypad_SetRow(4);
                return keyMap[row][col];
            }
        }
    }
    Keypad_SetRow(4);
    return '\0';
}
