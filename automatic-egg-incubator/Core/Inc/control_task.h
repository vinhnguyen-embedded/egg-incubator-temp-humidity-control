#ifndef CONTROL_TASK_H
#define CONTROL_TASK_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    BUZZER_OFF,
    BUZZER_ON,
    BUZZER_SILENCED
} BuzzerState_t;

typedef struct
{
    BuzzerState_t state;
    uint32_t silence_start_tick;
    bool silence_requested;
} Buzzer_t;


void ControlTask(void *argument);

#endif



