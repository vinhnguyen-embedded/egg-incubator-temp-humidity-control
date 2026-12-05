/* Thís file use to define the main data structure using in the project and for task communication */

#ifndef APP_TYPES_H
#define APP_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* 1. System operating mode */
typedef enum
{
    SYSTEM_MODE_AUTO = 0,
    SYSTEM_MODE_MANUAL
} SystemMode_t;

/* 2. Alarm flags */
typedef enum
{
    ALARM_NONE        			  = 0U,
    ALARM_TEMP_HIGH    				= (1U << 0),
    ALARM_TEMP_LOW            = (1U << 1),
    ALARM_HUMID_HIGH          = (1U << 2),
    ALARM_HUMID_LOW           = (1U << 3),
		ALARM_HUMID_TEMP_HIGH     = (1U << 4),
		ALARM_HUMID_TEMP_LOW      = (1U << 5),
    ALARM_SENSOR_FAULT        = (1U << 6)
} AlarmFlags_t;

/* 3. Shared sensor data - mutex_data */
typedef struct
{
    float temperature;
    float humidity;
    bool sensor_valid;
    uint32_t last_update_tick;
} SensorData_t;

/* 4. Shared system status - mutex_status */
typedef struct
{
    SystemMode_t mode;

    /* User configuration */
    float temp_setpoint;
    float humid_setpoint;
    float temp_fluctuation;
    float humid_fluctuation;

    /* Actuator commands */
    uint8_t heater_pwm;
    bool fan_on;
    bool humidifier_on;
    bool buzzer_on;
		bool Temp_warning_led;
		bool Humid_warning_led;
		
    /* Alarm information */
    uint32_t alarm_flags;
} SystemStatus_t;

/* 5. LCD -> Control command types */
typedef enum
{
    CMD_SET_MODE = 0,
    CMD_SET_TEMP_SETPOINT,
    CMD_SET_HUMID_SETPOINT,
    CMD_SET_TEMP_FLUCTUATION,
    CMD_SET_HUMID_FLUCTUATION,
    CMD_MANUAL_SET_HEATER_PWM,
    CMD_MANUAL_SET_FAN,
    CMD_MANUAL_SET_HUMIDIFIER,
    CMD_SILENCE_BUZZER
} CommandType_t;

/* 6. CommandQueue item */
typedef struct
{
    CommandType_t type;

    union
    {
        SystemMode_t mode;
        float setting;
        uint8_t duty;
        bool enabled;
    } value;

} Command_t;

#endif /* APP_TYPES_H */
