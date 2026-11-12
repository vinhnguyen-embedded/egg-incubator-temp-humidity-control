#include "buzzer.h"

#define BUZZER_TIMER_CLOCK_HZ 72000000UL
#define BUZZER_PRESCALER      71UL
#define BUZZER_COUNTER_HZ     (BUZZER_TIMER_CLOCK_HZ / (BUZZER_PRESCALER + 1UL))
#define BUZZER_CHANNEL TIM_CHANNEL_4
extern TIM_HandleTypeDef htim3;
	
/* ----------Public function------- */
static uint8_t buzzer_is_on = 0;

void Buzzer_Init(void)
{
    Buzzer_Off();
		Buzzer_SetFrequency(1000);
}

void Buzzer_On(void)
{
    if (buzzer_is_on)
        return;

    if (HAL_TIM_PWM_Start(&htim3, BUZZER_CHANNEL) == HAL_OK)
    {
        buzzer_is_on = 1;
    }
}

void Buzzer_Off(void)
{
    HAL_TIM_PWM_Stop(&htim3, BUZZER_CHANNEL);

    buzzer_is_on = 0;
}

void Buzzer_SetFrequency(uint32_t frequency)
{
    if (frequency == 0)
    {
        Buzzer_Off();
        return;
    }

    uint32_t period = BUZZER_COUNTER_HZ / frequency;

    // TIM3 has a 16-bit ARR
    if (period < 2 || period > 65536)
        return;

    uint32_t arr = period - 1;
    uint32_t pulse = period / 2;

    uint8_t was_on = buzzer_is_on;

    if (was_on)
        Buzzer_Off();

    __HAL_TIM_SET_AUTORELOAD(&htim3, arr);

    __HAL_TIM_SET_COMPARE(&htim3, BUZZER_CHANNEL, pulse);

    // Transfer preloaded ARR/CCR values before restarting
    __HAL_TIM_SET_COUNTER(&htim3, 0);
    htim3.Instance->EGR = TIM_EGR_UG;

    // Clear the update flag
    __HAL_TIM_CLEAR_FLAG(&htim3, TIM_FLAG_UPDATE);

    if (was_on)
        Buzzer_On();
}








