#include "actuator.h"

void Actuator_Init(void)
{
    Fan_Off();
    Humidifier_Off();
		TempLED_Off();
    HumLED_Off();
}

// ==================== FAN ====================
void Fan_On(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);
}


void Fan_Off(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
}


void Fan_Toggle(void)
{
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_14);
}

// ================= HUMIDIFIER =================

void Humidifier_On(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
}


void Humidifier_Off(void)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
}


void Humidifier_Toggle(void)
{
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_12);
}


// ============== TEMPERATURE LED ==============

void TempLED_On(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_SET);
}

void TempLED_Off(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2, GPIO_PIN_RESET);
}

void TempLED_Toggle(void)
{
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_2);
}

// =============== HUMIDITY LED ===============

void HumLED_On(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_SET);
}

void HumLED_Off(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);
}

void HumLED_Toggle(void)
{
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_3);
}































