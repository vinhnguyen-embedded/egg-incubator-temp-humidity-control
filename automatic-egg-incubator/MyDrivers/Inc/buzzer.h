#ifndef BUZZER
#define BUZZER

#include "main.h"
#include <stdint.h>

// Initialize the buzzer driver
void Buzzer_Init(void);

// Turn on the buzzer
void Buzzer_On(void);

// Turn off the buzzer
void Buzzer_Off(void);

// Set buzzer frequency in Hz
void Buzzer_SetFrequency(uint32_t frequency);

#endif
