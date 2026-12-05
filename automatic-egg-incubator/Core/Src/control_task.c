#include "control_task.h"
#include "app_tasks.h"
#include "cmsis_os2.h"

/* Hardware Drivers */
#include "PTC.h"
#include "actuator.h"
#include "buzzer.h"

/* Critical limits */
#define TEMP_EXCEED_LIMIT    2.0f
#define HUM_EXCEED_LIMIT    10.0f
#define BUZZER_SILENCE_TIME_S  10U

/*private variable*/
static Buzzer_t buzzer = {
    .state = BUZZER_OFF,
    .silence_start_tick = 0U,
    .silence_requested = false
};

#define AUTO_HEATER_DUTY        70U
#define MANUAL_HEATER_DUTY      50U
#define STABILIZATION_TIME_S    30U
#define SENSOR_MAX_AGE_S         5U

/* Initial stabilization */
static bool system_stabilized = false;
static bool stabilization_counting = false;
static uint32_t stabilization_start_tick = 0U;
// use to wait for first temp and hum control

/*private function */
static bool Control_CheckSafety(SystemStatus_t *status ,SensorData_t data);
static void Control_ProcessCommand(SystemStatus_t *status,Command_t cmd);
static void Control_UpdateAlarmFlags(SystemStatus_t *sys, SensorData_t sensor);
static void Control_ApplyOutputs(SystemStatus_t status);

// use for auto mode
static void Control_RunAuto(SystemStatus_t *sys, SensorData_t sensor);
static bool Control_IsSensorUsable(SensorData_t sensor);

// Use to check the first run of the system
static void Control_CheckStabilization(
    const SystemStatus_t *sys,
    SensorData_t sensor,
    bool critical);
		
// Buzzer control
static void Control_UpdateBuzzer(SystemStatus_t *sys, bool critical);

static uint32_t Check_ExceedRange(
    float temp,
    float hum,
    const SystemStatus_t *sys);
/* End private function */

/*The main task function*/
void ControlTask(void *argument)
{
    (void)argument;

    /* Local variables */
    SensorData_t sensor_local = {0};

    SystemStatus_t status_local = {
        .mode = SYSTEM_MODE_AUTO
    };

    Command_t cmd = {
        .type = CMD_SET_MODE
    };


    for (;;)
    {
        /* 1. Read current system status */
        if (osMutexAcquire(MutexStatusHandle, osWaitForever) == osOK)
        {
            status_local = status;
            osMutexRelease(MutexStatusHandle);
        }

        /* 2. Receive and process commands */
        while (osMessageQueueGet(CommandQueueHandle,
                                 &cmd, NULL, 0) == osOK)
        {
            Control_ProcessCommand(&status_local, cmd);
        }

        /* 3. Read sensor data */
        if (osMutexAcquire(MutexDataHandle, osWaitForever) == osOK)
        {
            sensor_local = data;
            osMutexRelease(MutexDataHandle);
        }
				
				 
        /* 4. Check safety conditions */
        bool inhibit_control = Control_CheckSafety(&status_local, sensor_local);

        /* Safety flags contain only critical conditions at this point. */
        bool critical = (status_local.alarm_flags &                    
                         (ALARM_SENSOR_FAULT | ALARM_TEMP_HIGH |
                          ALARM_HUMID_HIGH)) != 0U;

        if (!inhibit_control && status_local.mode == SYSTEM_MODE_AUTO)
        {
            Control_RunAuto(&status_local, sensor_local);
        }

        /* Update warnings in both AUTO and MANUAL */
        Control_UpdateAlarmFlags(&status_local, sensor_local);

        /* Check initial stabilization */
        Control_CheckStabilization(&status_local, sensor_local, critical);

        /* Update Buzzer FSM */
        Control_UpdateBuzzer(&status_local, critical);

        /* Apply hardware outputs */
        Control_ApplyOutputs(status_local);

        /* 7. Update shared system status */
        if (osMutexAcquire(MutexStatusHandle, osWaitForever) == osOK)
        {
            status = status_local;
            osMutexRelease(MutexStatusHandle);
        }

        /* 8. Task delay */
        osDelay(100);
    }
}

static void Control_ProcessCommand(SystemStatus_t *sys, Command_t cmd)
{
    switch (cmd.type)
    {
        /* 1. Change system mode */
        case CMD_SET_MODE:
            if (cmd.value.mode == SYSTEM_MODE_AUTO ||
                cmd.value.mode == SYSTEM_MODE_MANUAL)
            {
                if (sys->mode != cmd.value.mode)
                {
                    sys->mode = cmd.value.mode;

                    // Reset outputs when changing mode
                    sys->heater_pwm = 0U;
                    sys->fan_on = false;
                    sys->humidifier_on = false;
                }
            }
            break;

        /* 2. Set temperature */
        case CMD_SET_TEMP_SETPOINT:
            if (cmd.value.setting >= 30.0f &&
                cmd.value.setting <= 40.0f)
            {
                sys->temp_setpoint = cmd.value.setting;
            }
            break;

        /* 3. Set humidity */
        case CMD_SET_HUMID_SETPOINT:
            if (cmd.value.setting >= 45.0f &&
                cmd.value.setting <= 80.0f)
            {
                sys->humid_setpoint = cmd.value.setting;
            }
            break;

        /* 4. Set temperature fluctuation */
        case CMD_SET_TEMP_FLUCTUATION:
            if (cmd.value.setting >= 0.2f &&
                cmd.value.setting <= 1.0f)
            {
                sys->temp_fluctuation = cmd.value.setting;
            }
            break;

        /* 5. Set humidity fluctuation */
        case CMD_SET_HUMID_FLUCTUATION:
            if (cmd.value.setting >= 3.0f &&
                cmd.value.setting <= 10.0f)
            {
                sys->humid_fluctuation = cmd.value.setting;
            }
            break;

        /* 6. Manual heater control */
        case CMD_MANUAL_SET_HEATER_PWM:
            if (sys->mode == SYSTEM_MODE_MANUAL &&
                (cmd.value.duty == 0U ||
                 cmd.value.duty == MANUAL_HEATER_DUTY))
            {
                sys->heater_pwm = cmd.value.duty;
            }
            break;

        /* 7. Manual fan control */
        case CMD_MANUAL_SET_FAN:
            if (sys->mode == SYSTEM_MODE_MANUAL)
            {
                sys->fan_on = cmd.value.enabled;
            }
            break;

        /* 8. Manual humidifier control */
        case CMD_MANUAL_SET_HUMIDIFIER:
            if (sys->mode == SYSTEM_MODE_MANUAL)
            {
                sys->humidifier_on = cmd.value.enabled;
            }
            break;

        /* 9. Silence buzzer */
				case CMD_SILENCE_BUZZER:
						if (buzzer.state == BUZZER_ON &&
								!buzzer.silence_requested)
						{
								buzzer.silence_requested = true;
						}
						break;

        default:
            break;
    }
}

static uint32_t Check_ExceedRange(
    float temp,
    float hum,
    const SystemStatus_t *sys)
{
    uint32_t alarm = ALARM_NONE;

    if (temp - sys->temp_setpoint > TEMP_EXCEED_LIMIT)
    {
        alarm |= ALARM_TEMP_HIGH;
    }

    if (hum - sys->humid_setpoint > HUM_EXCEED_LIMIT)
    {
        alarm |= ALARM_HUMID_HIGH;
    }

    return alarm;
}

/* Check system safety */
static bool Control_CheckSafety(
    SystemStatus_t *sys,
    SensorData_t sensor)
{
    /* 1. Sensor fault */
    if (!Control_IsSensorUsable(sensor))
    {
        sys->alarm_flags = ALARM_SENSOR_FAULT;
        sys->mode = SYSTEM_MODE_AUTO;

        sys->heater_pwm = 0U;
        sys->fan_on = false;
        sys->humidifier_on = false;

        return true;
    }

    /* 2. Check critical conditions */
    uint32_t alarm = Check_ExceedRange(
        sensor.temperature,
        sensor.humidity,
        sys
    );

    sys->alarm_flags = alarm;

    /* 3. Critical temperature */
    if (alarm & ALARM_TEMP_HIGH)
    {
        sys->mode = SYSTEM_MODE_AUTO;

        sys->heater_pwm = 0U;
        sys->humidifier_on = false;
        sys->fan_on = true;

        return true;
    }

    /* 4. Critical humidity only */
    if (alarm & ALARM_HUMID_HIGH)
    {
        sys->humidifier_on = false;
        /* Allow temperature control to continue */
        return false;
    }

    /* 5. No critical condition */

    return false;
}

static void Control_UpdateBuzzer(SystemStatus_t *sys, bool critical)
{
    uint32_t current_tick = osKernelGetTickCount();
    uint32_t timeout = BUZZER_SILENCE_TIME_S * osKernelGetTickFreq();

    /* No CRITICAL condition */
    if (!critical)
    {
        buzzer.state = BUZZER_OFF;
    }
    else
    {
        switch (buzzer.state)
        {
            case BUZZER_OFF:
                buzzer.state = BUZZER_ON;
                break;

            case BUZZER_ON:
                if (buzzer.silence_requested)
                {
                    buzzer.state = BUZZER_SILENCED;
                    buzzer.silence_start_tick = current_tick;
                }
                break;

            case BUZZER_SILENCED:
                if ((uint32_t)(current_tick - buzzer.silence_start_tick)
                    >= timeout)
                {
                    buzzer.state = BUZZER_ON;
                }
                break;

            default:
                buzzer.state = BUZZER_OFF;
                break;
        }
    }

    /* Clear silence request */
    buzzer.silence_requested = false;

    /* Update buzzer output */
    sys->buzzer_on = (buzzer.state == BUZZER_ON);
}

static bool Control_IsSensorUsable(SensorData_t sensor)
{
    if (!sensor.sensor_valid)
    {
        return false;
    }

    uint32_t current_tick = osKernelGetTickCount();
    uint32_t timeout = SENSOR_MAX_AGE_S * osKernelGetTickFreq();

    return ((uint32_t)(current_tick - sensor.last_update_tick)
            <= timeout);
}

static void Control_RunAuto(SystemStatus_t *sys, SensorData_t sensor)
{
    if (sys == NULL)
    {
        return;
    }

    /* Sensor validity has already been checked by Safety. */
    /* 2. Calculate control thresholds */
    float temp_low  = sys->temp_setpoint - sys->temp_fluctuation;
    float temp_high = sys->temp_setpoint + sys->temp_fluctuation;

    float humid_low  = sys->humid_setpoint - sys->humid_fluctuation;
    float humid_high = sys->humid_setpoint + sys->humid_fluctuation;

    /* 3. Temperature control - Hysteresis */
    if (sensor.temperature <= temp_low)
    {
        sys->heater_pwm = AUTO_HEATER_DUTY;
    }
    else if (sensor.temperature >= temp_high)
    {
        sys->heater_pwm = 0U;
    }
    /* Inside hysteresis band: keep previous heater state */

    /* 4. Fan control - Continuous circulation */
    sys->fan_on = true;

    /* 5. Humidity control - Hysteresis */
    if (sensor.humidity <= humid_low)
    {
        sys->humidifier_on = true;
    }
    else if (sensor.humidity >= humid_high)
    {
        sys->humidifier_on = false;
    }
    /* Inside hysteresis band: keep previous humidifier state */

}

static void Control_UpdateAlarmFlags(SystemStatus_t *sys, SensorData_t sensor)
{
    /* Safety has already reset flags and recorded critical conditions. */
    if (sys->alarm_flags & ALARM_SENSOR_FAULT)
    {
        return;
    }

    float temp_low  = sys->temp_setpoint - sys->temp_fluctuation;
    float temp_high = sys->temp_setpoint + sys->temp_fluctuation;
    float humid_low  = sys->humid_setpoint - sys->humid_fluctuation;
    float humid_high = sys->humid_setpoint + sys->humid_fluctuation;

    /* Update temperature warning */
    if (sensor.temperature < temp_low)
    {
        sys->alarm_flags |= ALARM_TEMP_LOW;
    }
    else if (sensor.temperature > temp_high)
    {
        sys->alarm_flags |= ALARM_TEMP_HIGH;
    }

    /* Update humidity warning */
    if (sensor.humidity < humid_low)
    {
        sys->alarm_flags |= ALARM_HUMID_LOW;
    }
    else if (sensor.humidity > humid_high)
    {
        sys->alarm_flags |= ALARM_HUMID_HIGH;
    }
}

static void Control_CheckStabilization(
    const SystemStatus_t *sys,
    SensorData_t sensor,
    bool critical)
{
    if (sys == NULL)
    {
        return;
    }

    /* 1. Already stabilized */
    if (system_stabilized)
    {
        return;
    }

    /* 2. Only count during valid AUTO operation */
    if (sys->mode != SYSTEM_MODE_AUTO ||
        critical ||
        !Control_IsSensorUsable(sensor))
    {
        stabilization_counting = false;
        return;
    }

    /* 3. Check stabilization range */
    bool temp_stable =
        (sensor.temperature >=
            sys->temp_setpoint - sys->temp_fluctuation) &&
        (sensor.temperature <=
            sys->temp_setpoint + sys->temp_fluctuation);

    bool humid_stable =
        (sensor.humidity >=
            sys->humid_setpoint - sys->humid_fluctuation) &&
        (sensor.humidity <=
            sys->humid_setpoint + sys->humid_fluctuation);

    /* 4. Reset counting if either condition is not satisfied */
    if (!temp_stable || !humid_stable)
    {
        stabilization_counting = false;
        return;
    }

    uint32_t current_tick = osKernelGetTickCount();

    /* 5. Start stabilization timer */
    if (!stabilization_counting)
    {
        stabilization_start_tick = current_tick;
        stabilization_counting = true;
        return;
    }

    /* 6. Check stabilization duration */
    uint32_t timeout = STABILIZATION_TIME_S * osKernelGetTickFreq();

    if ((uint32_t)(current_tick - stabilization_start_tick)
        >= timeout)
    {
        system_stabilized = true;
        stabilization_counting = false;
    }
}

static void Control_ApplyOutputs(SystemStatus_t status)
{
    /* Fan ON before heating */
    if (status.fan_on)
    {
        Fan_On();
    }

    /* PTC */
    if (status.heater_pwm > 0U)
    {
        PTC_SetDuty(status.heater_pwm);
    }
    else
    {
        PTC_Off();
    }

    /* Fan OFF after updating PTC */
    if (!status.fan_on)
    {
        Fan_Off();
    }

    /* Humidifier */
    if (status.humidifier_on)
    {
        Humidifier_On();
    }
    else
    {
        Humidifier_Off();
    }

    /* Temperature warning LED */
    if (status.alarm_flags & (ALARM_TEMP_HIGH | ALARM_TEMP_LOW))
    {
        TempLED_On();
    }
    else
    {
        TempLED_Off();
    }

    /* Humidity warning LED */
    if (status.alarm_flags & (ALARM_HUMID_HIGH | ALARM_HUMID_LOW))
    {
        HumLED_On();
    }
    else
    {
        HumLED_Off();
    }

    /* Buzzer */
    if (status.buzzer_on)
    {
        Buzzer_On();
    }
    else
    {
        Buzzer_Off();
    }
}





