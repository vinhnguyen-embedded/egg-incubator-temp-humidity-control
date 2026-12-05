#include "app_tasks.h"

#include "sensor_task.h"
#include "keypad_task.h"
#include "control_task.h"
#include "lcd_task.h"

/* 1. Shared data */
SensorData_t data = {
    .temperature = 0.0f,
    .humidity = 0.0f,
    .sensor_valid = false,
    .last_update_tick = 0U
};

SystemStatus_t status = {
    .mode = SYSTEM_MODE_AUTO,
    .temp_setpoint = 37.5f,
    .humid_setpoint = 60.0f,
    .temp_fluctuation = 0.5f,
    .humid_fluctuation = 5.0f,

    .heater_pwm = 0U,
    .fan_on = false,
    .humidifier_on = false,
    .buzzer_on = false,
		.Temp_warning_led = false,
		.Humid_warning_led = false,
    .alarm_flags = ALARM_NONE
};

/* 2. Queue handles */
osMessageQueueId_t KeyQueueHandle = NULL;
osMessageQueueId_t CommandQueueHandle = NULL;

/* 3. Mutex handles */
osMutexId_t MutexDataHandle = NULL;
osMutexId_t MutexStatusHandle = NULL;

/* 4. Task handles */
static osThreadId_t SensorTaskHandle = NULL;
static osThreadId_t KeypadTaskHandle = NULL;
static osThreadId_t ControlTaskHandle = NULL;
static osThreadId_t LCDTaskHandle = NULL;

/* 5. Task attributes */
static const osThreadAttr_t sensorTask_attr = {
    .name = "SensorTask",
    .stack_size = 512,
    .priority = osPriorityNormal
};

static const osThreadAttr_t keypadTask_attr = {
    .name = "KeypadTask",
    .stack_size = 256,
    .priority = osPriorityAboveNormal
};

static const osThreadAttr_t controlTask_attr = {
    .name = "ControlTask",
    .stack_size = 1024,
    .priority = osPriorityHigh
};

static const osThreadAttr_t lcdTask_attr = {
    .name = "LCDTask",
    .stack_size = 1024,
    .priority = osPriorityBelowNormal
};

/* 6. Initialize FreeRTOS objects */
bool App_Tasks_Init(void)
{
    /* Create queues */
    KeyQueueHandle = osMessageQueueNew(
        10, sizeof(char), NULL
    );

    CommandQueueHandle = osMessageQueueNew(
        10, sizeof(Command_t), NULL
    );

    /* Create mutexes */
    MutexDataHandle = osMutexNew(NULL);
    MutexStatusHandle = osMutexNew(NULL);

    if (KeyQueueHandle == NULL ||
        CommandQueueHandle == NULL ||
        MutexDataHandle == NULL ||
        MutexStatusHandle == NULL)
    {
        return false;
    }

    /* Create tasks */
    SensorTaskHandle = osThreadNew(
        SensorTask, NULL, &sensorTask_attr
    );

    KeypadTaskHandle = osThreadNew(
        KeypadTask, NULL, &keypadTask_attr
    );

    ControlTaskHandle = osThreadNew(
        ControlTask, NULL, &controlTask_attr
    );

    LCDTaskHandle = osThreadNew(
        LCDTask, NULL, &lcdTask_attr
    );

    if (SensorTaskHandle == NULL ||
        KeypadTaskHandle == NULL ||
        ControlTaskHandle == NULL ||
        LCDTaskHandle == NULL)
    {
        return false;
    }

    return true;
}

