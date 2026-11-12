#ifndef PTC
#define PTC

#include "main.h"
#include <stdint.h>

void PTC_Init(void);
void PTC_Off(void);
void PTC_SetDuty(uint8_t duty);
void PTC_SetFrequency(uint32_t freq);

#endif




