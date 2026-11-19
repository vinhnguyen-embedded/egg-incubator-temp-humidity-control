#ifndef APP_TASKS_H
#define APP_TASKS_H

#include <stdbool.h>
#include "cmsis_os2.h"
#include "app_types.h"

/* =========================================================
 * 1. SHARED APPLICATION DATA
 * ========================================================= */

/* Sensor data - Updated by SensorTask */
extern SensorData_t data;

/* System status - Updated by ControlTask */
extern SystemStatus_t status;


/* =========================================================
 * 2. MESSAGE QUEUES
 * ========================================================= */

/* KeypadTask -> LCDTask */
extern osMessageQueueId_t KeyQueueHandle;

/* LCDTask -> ControlTask */
extern osMessageQueueId_t CommandQueueHandle;


/* =========================================================
 * 3. MUTEXES
 * ========================================================= */

/* Protect shared sensor data */
extern osMutexId_t MutexDataHandle;

/* Protect shared system status */
extern osMutexId_t MutexStatusHandle;


/* =========================================================
 * 4. FUNCTION PROTOTYPES
 * ========================================================= */

/* Initialize application queues and mutexes */
bool App_Tasks_Init(void);

#endif /* APP_TASKS_H */

