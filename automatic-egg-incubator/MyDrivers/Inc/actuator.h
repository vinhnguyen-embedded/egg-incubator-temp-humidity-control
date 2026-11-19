#ifndef ACTUATOR
#define ACTUATOR

#include "main.h"

// Initialize actuators
void Actuator_Init(void);

// Fan control
void Fan_On(void);
void Fan_Off(void);

// Humidifier control
void Humidifier_On(void);
void Humidifier_Off(void);

// Temperature warning LED
void TempLED_On(void);
void TempLED_Off(void);
void TempLED_Toggle(void);

// Humidity warning LED
void HumLED_On(void);
void HumLED_Off(void);
void HumLED_Toggle(void);

void Fan_Toggle(void);
void Humidifier_Toggle(void);
#endif


