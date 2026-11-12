
#include "PTC.h"

extern TIM_HandleTypeDef htim1;

#define PTC_TIM_CLK    1000000UL
#define PTC_CHANNEL    TIM_CHANNEL_1

static uint8_t ptc_duty = 0;

void PTC_Init(void)
{
    ptc_duty = 0;

    __HAL_TIM_SET_COMPARE(&htim1, PTC_CHANNEL, 0);

    HAL_TIM_PWM_Start(&htim1, PTC_CHANNEL);
}

void PTC_SetDuty(uint8_t duty)
{
    if (duty > 100)
    {
        duty = 100;
    }

    ptc_duty = duty;

    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim1);

    uint32_t ccr = ((arr + 1) * duty) / 100;

    __HAL_TIM_SET_COMPARE(&htim1, PTC_CHANNEL, ccr);
}

void PTC_Off(void)
{
    PTC_SetDuty(0);
}

void PTC_SetFrequency(uint32_t freq)
{
    if (freq == 0)
    {
        return;
    }

    uint32_t period = PTC_TIM_CLK / freq;

    if (period == 0 || period > 65536UL)
    {
        return;
    }

    uint32_t arr = period - 1;

    // Dung PWM truoc khi thay doi tan so
    HAL_TIM_PWM_Stop(&htim1, PTC_CHANNEL);

    // Cap nhat ARR
    __HAL_TIM_SET_AUTORELOAD(&htim1, arr);

    // Dat lai bo dem
    __HAL_TIM_SET_COUNTER(&htim1, 0);

    // Tinh lai CCR de giu nguyen duty cycle
    PTC_SetDuty(ptc_duty);

    // Khoi dong lai PWM
    HAL_TIM_PWM_Start(&htim1, PTC_CHANNEL);
}
