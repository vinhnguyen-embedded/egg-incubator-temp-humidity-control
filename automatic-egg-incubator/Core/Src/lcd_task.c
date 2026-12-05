#include "lcd_task.h"
#include "app_tasks.h"
#include "lcd_i2c.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define LCD_COLS                 16U
#define LCD_TASK_PERIOD_TICKS    200U
#define UI_INPUT_BUFFER_SIZE     8U
#define UI_MAX_INTEGER_DIGITS    3U
#define MANUAL_HEATER_ON_DUTY  50U  /* Configure to suit the PTC and power stage. */
#define MANUAL_CONFIRM_CYCLES    5U   /* 5 LCD cycles to observe MANUAL mode. */

/* Accepted settings entered from the keypad. */
#define TEMP_SET_MIN           30.0f
#define TEMP_SET_MAX           40.0f
#define HUMID_SET_MIN          45.0f
#define HUMID_SET_MAX          80.0f
#define TEMP_FLUC_MIN           0.2f
#define TEMP_FLUC_MAX           1.0f
#define HUMID_FLUC_MIN          3.0f
#define HUMID_FLUC_MAX         10.0f

typedef enum
{
    UI_HOME,
    UI_SELECT_FUNCTION,
    UI_MANUAL,
    UI_SET_TEMP,
    UI_SET_HUMID,
    UI_SET_TEMP_FLUC,
    UI_SET_HUMID_FLUC
} UI_Screen_t;

typedef struct
{
    UI_Screen_t current_screen;
    char input_buffer[UI_INPUT_BUFFER_SIZE];
    uint8_t input_index;
    uint8_t integer_digits;
    bool has_decimal;
    bool has_fraction_digit;
    bool queue_error;
    bool input_error;
    bool manual_confirmed;
    uint8_t manual_wait_cycles;
} UI_State_t;

static UI_State_t ui =
{
    .current_screen = UI_HOME,
    .input_buffer = "",
    .input_index = 0U,
    .integer_digits = 0U,
    .has_decimal = false,
    .has_fraction_digit = false,
    .queue_error = false,
    .input_error = false,
    .manual_confirmed = false,
    .manual_wait_cycles = 0U
};

static void LCD_ResetInput(void)
{
    ui.input_buffer[0] = '\0';
    ui.input_index = 0U;
    ui.integer_digits = 0U;
    ui.has_decimal = false;
    ui.has_fraction_digit = false;
    ui.input_error = false;
}

static void LCD_GotoHome(void)
{
    ui.current_screen = UI_HOME;
    ui.manual_confirmed = false;
    ui.manual_wait_cycles = 0U;
    LCD_ResetInput();
}

static void LCD_StartInput(UI_Screen_t screen)
{
    LCD_ResetInput();
    ui.current_screen = screen;
}

/* Return false if CommandQueue is full or unavailable. */
static bool LCD_SendCommand(const Command_t *command)
{
    return osMessageQueuePut(CommandQueueHandle, command, 0U, 0U) == osOK;
}

static bool LCD_SendMode(SystemMode_t mode)
{
    Command_t cmd = {
        .type = CMD_SET_MODE,
        .value.mode = SYSTEM_MODE_AUTO
    };
    cmd.type = CMD_SET_MODE;
    cmd.value.mode = mode;
    return LCD_SendCommand(&cmd);
}

static bool LCD_SendSilenceBuzzer(void)
{
    Command_t cmd = {
        .type = CMD_SET_MODE,
        .value.mode = SYSTEM_MODE_AUTO
    };
    cmd.type = CMD_SILENCE_BUZZER;
    return LCD_SendCommand(&cmd);
}

/* Accept at most 3 integer digits and 1 fractional digit. */
static void LCD_AppendDigit(char key)
{
    if (ui.has_decimal)
    {
        if (ui.has_fraction_digit)
        {
            return;
        }
        ui.has_fraction_digit = true;
    }
    else
    {
        if (ui.integer_digits >= UI_MAX_INTEGER_DIGITS)
        {
            return;
        }
        ++ui.integer_digits;
    }

    if (ui.input_index < (UI_INPUT_BUFFER_SIZE - 1U))
    {
        ui.input_buffer[ui.input_index++] = key;
        ui.input_buffer[ui.input_index] = '\0';
    }
}

static void LCD_AppendDecimal(void)
{
    if (ui.has_decimal)
    {
        return;
    }

    /* An initial '*' is interpreted as '0.'. */
    if (ui.input_index == 0U)
    {
        LCD_AppendDigit('0');
    }

    if (ui.input_index < (UI_INPUT_BUFFER_SIZE - 1U))
    {
        ui.input_buffer[ui.input_index++] = '.';
        ui.input_buffer[ui.input_index] = '\0';
        ui.has_decimal = true;
    }
}

/* Input contains only digits and (optionally) one dot. */
static float LCD_ParseInput(void)
{
    float result = 0.0f;
    bool fraction = false;
    for (uint8_t i = 0U; i < ui.input_index; ++i)
    {
        char c = ui.input_buffer[i];
        if (c == '.')
        {
            fraction = true;
        }
        else if (!fraction)
        {
            result = result * 10.0f + (float)(c - '0');
        }
        else
        {
            result += (float)(c - '0') / 10.0f;
        }
    }
    return result;
}

/* Validate the requested value before sending it to ControlTask. */
static bool LCD_IsValidInput(UI_Screen_t screen, float value)
{
    switch (screen)
    {
        case UI_SET_TEMP:
            return value >= TEMP_SET_MIN && value <= TEMP_SET_MAX;

        case UI_SET_HUMID:
            return value >= HUMID_SET_MIN && value <= HUMID_SET_MAX;

        case UI_SET_TEMP_FLUC:
            return value >= TEMP_FLUC_MIN && value <= TEMP_FLUC_MAX;

        case UI_SET_HUMID_FLUC:
            return value >= HUMID_FLUC_MIN && value <= HUMID_FLUC_MAX;

        default:
            return false;
    }
}

static bool LCD_FinishInput(void)
{
    if (ui.input_index == 0U)
    {
        ui.input_error = true;
        return false;
    }

    float value = LCD_ParseInput();

    if (!LCD_IsValidInput(ui.current_screen, value))
    {
        /* Reject the setting and allow the user to enter a new value. */
        LCD_ResetInput();
        ui.input_error = true;
        return false;
    }

    Command_t cmd = {
        .type = CMD_SET_MODE,
        .value.mode = SYSTEM_MODE_AUTO
    };
    switch (ui.current_screen)
    {
        case UI_SET_TEMP:
            cmd.type = CMD_SET_TEMP_SETPOINT;
            break;
        case UI_SET_HUMID:
            cmd.type = CMD_SET_HUMID_SETPOINT;
            break;
        case UI_SET_TEMP_FLUC:
            cmd.type = CMD_SET_TEMP_FLUCTUATION;
            break;
        case UI_SET_HUMID_FLUC:
            cmd.type = CMD_SET_HUMID_FLUCTUATION;
            break;
        default:
            return false;
    }
    cmd.value.setting = value;

    if (!LCD_SendCommand(&cmd))
    {
        ui.queue_error = true;
        return false;  /* Keep the input so '#' can retry. */
    }

    LCD_GotoHome();
    return true;
}

static void LCD_SelectFunction(char key)
{
    switch (key)
    {
        case '0':
            if (LCD_SendMode(SYSTEM_MODE_MANUAL))
            {
                ui.current_screen = UI_MANUAL;
                ui.manual_confirmed = false;
                ui.manual_wait_cycles = 0U;
            }
            else
            {
                ui.queue_error = true;
            }
            break;
        case '1':
            if (LCD_SendMode(SYSTEM_MODE_AUTO))
            {
                LCD_GotoHome();
            }
            else
            {
                ui.queue_error = true;
            }
            break;
        case '2': LCD_StartInput(UI_SET_TEMP);       break;
        case '3': LCD_StartInput(UI_SET_HUMID);      break;
        case '4': LCD_StartInput(UI_SET_TEMP_FLUC);  break;
        case '5': LCD_StartInput(UI_SET_HUMID_FLUC); break;
        case '*': LCD_GotoHome();                    break;
        default:  break; /* Ignore unavailable functions. */
    }
}

static void LCD_ProcessManualKey(char key, SystemStatus_t *sys)
{
    if (key == '#')
    {
        if (LCD_SendMode(SYSTEM_MODE_AUTO))
        {
            LCD_GotoHome();
        }
        else
        {
            ui.queue_error = true;
        }
        return;
    }

    if (key == '*')
    {
        ui.queue_error = !LCD_SendSilenceBuzzer();
        return;
    }

    /* Do not actuate until ControlTask has really enabled MANUAL. */
    if (sys->mode != SYSTEM_MODE_MANUAL)
    {
        return;
    }

    Command_t cmd = {
        .type = CMD_SET_MODE,
        .value.mode = SYSTEM_MODE_AUTO
    };
    switch (key)
    {
        case '1':
            cmd.type = CMD_MANUAL_SET_HUMIDIFIER;
            cmd.value.enabled = !sys->humidifier_on;
            break;
        case '2':
            cmd.type = CMD_MANUAL_SET_HEATER_PWM;
            cmd.value.duty = (sys->heater_pwm > 0U)
                                ? 0U : MANUAL_HEATER_ON_DUTY;
            break;
        case '3':
            cmd.type = CMD_MANUAL_SET_FAN;
            cmd.value.enabled = !sys->fan_on;
            break;
        default:
            return;
    }
    if (LCD_SendCommand(&cmd))
    {
        /* Update this local snapshot for multiple keys in one LCD cycle.
           The shared 'status' is still owned exclusively by ControlTask. */
        if (key == '1') sys->humidifier_on = cmd.value.enabled;
        if (key == '2') sys->heater_pwm = cmd.value.duty;
        if (key == '3') sys->fan_on = cmd.value.enabled;
    }
    else
    {
        ui.queue_error = true;
    }
}

static void LCD_ProcessKey(char key, SystemStatus_t *sys)
{
    ui.queue_error = false;
    ui.input_error = false;

    switch (ui.current_screen)
    {
        case UI_HOME:
            if (key == '#')
            {
                ui.current_screen = UI_SELECT_FUNCTION;
            }
            else if (key == '*')
            {
                ui.queue_error = !LCD_SendSilenceBuzzer();
            }
            break;

        case UI_SELECT_FUNCTION:
            LCD_SelectFunction(key);
            break;

        case UI_MANUAL:
            LCD_ProcessManualKey(key, sys);
            break;

        case UI_SET_TEMP:
        case UI_SET_HUMID:
        case UI_SET_TEMP_FLUC:
        case UI_SET_HUMID_FLUC:
            if (key >= '0' && key <= '9')
            {
                LCD_AppendDigit(key);
            }
            else if (key == '*')
            {
                LCD_AppendDecimal();
            }
            else if (key == '#')
            {
                (void)LCD_FinishInput();
            }
            break;

        default:
            LCD_GotoHome();
            break;
    }
}

/* Reflect ControlTask safety overrides without discarding an editing buffer. */
static void LCD_SyncManualScreen(const SystemStatus_t *sys)
{
    if (ui.current_screen != UI_MANUAL)
    {
        return;
    }

    if (sys->mode == SYSTEM_MODE_MANUAL)
    {
        ui.manual_confirmed = true;
        ui.manual_wait_cycles = 0U;
    }
    else if (ui.manual_confirmed)
    {
        /* The controller switched MANUAL -> AUTO (e.g., alarm). */
        LCD_GotoHome();
    }
    else if (++ui.manual_wait_cycles >= MANUAL_CONFIRM_CYCLES)
    {
        /* MANUAL command was not accepted or has not taken effect. */
        LCD_GotoHome();
    }
}

static void LCD_FormatOneDecimal(float value, char *out, size_t out_size)
{
    long scaled = (long)(value * 10.0f + (value >= 0.0f ? 0.5f : -0.5f));
    if (scaled < 0L)
    {
        long magnitude = -scaled;
        (void)snprintf(out, out_size, "-%ld.%ld",
                       magnitude / 10L, magnitude % 10L);
    }
    else
    {
        (void)snprintf(out, out_size, "%ld.%ld",
                       scaled / 10L, scaled % 10L);
    }
}

static void LCD_PadLine(char line[LCD_COLS + 1U])
{
    size_t len = strlen(line);
    while (len < LCD_COLS)
    {
        line[len++] = ' ';
    }
    line[LCD_COLS] = '\0';
}

static void LCD_BuildLine1(char line[LCD_COLS + 1U],
                           const SensorData_t *sensor,
                           const SystemStatus_t *sys)
{
    char temp[12] = "--.-";
    char humid[12] = "--.-";

    if (sensor->sensor_valid)
    {
        LCD_FormatOneDecimal(sensor->temperature, temp, sizeof(temp));
        LCD_FormatOneDecimal(sensor->humidity, humid, sizeof(humid));
    }

    (void)snprintf(line, LCD_COLS + 1U, "T:%.5s H:%.5s", temp, humid);
    LCD_PadLine(line);
    line[15] = (sys->mode == SYSTEM_MODE_AUTO) ? 'A' : 'M';
}

static const char *LCD_InputPrompt(void)
{
    switch (ui.current_screen)
    {
        case UI_SET_TEMP:       return "Enter T: ";
        case UI_SET_HUMID:      return "Enter H: ";
        case UI_SET_TEMP_FLUC:  return "Enter dT: ";
        case UI_SET_HUMID_FLUC: return "Enter dH: ";
        default:                return "";
    }
}

static void LCD_BuildLine2(char line[LCD_COLS + 1U],
                           const SensorData_t *sensor,
                           const SystemStatus_t *sys)
{
    const char *message = NULL;

    if (sys->alarm_flags & ALARM_SENSOR_FAULT)
        message = "Sensor Error";
    else if (sys->alarm_flags & ALARM_TEMP_HIGH)
        message = "Temp High";
    else if (sys->alarm_flags & ALARM_TEMP_LOW)
        message = "Temp Low";
    else if (sys->alarm_flags & ALARM_HUMID_HIGH)
        message = "Humid High";
    else if (sys->alarm_flags & ALARM_HUMID_LOW)
        message = "Humid Low";
		else if (sys->alarm_flags & ALARM_HUMID_TEMP_HIGH)
        message = "H and T HIGH";
		else if (sys->alarm_flags & ALARM_HUMID_TEMP_LOW)
        message = "H and T LOW";
    else if (ui.queue_error)
        message = "Queue Full";
    else if (ui.input_error)
        message = "Invalid Value";
    else if (ui.current_screen == UI_SELECT_FUNCTION)
        message = "Select: 0-5";
    else if (ui.current_screen == UI_SET_TEMP ||
             ui.current_screen == UI_SET_HUMID ||
             ui.current_screen == UI_SET_TEMP_FLUC ||
             ui.current_screen == UI_SET_HUMID_FLUC)
    {
        (void)snprintf(line, LCD_COLS + 1U, "%s%s",
                       LCD_InputPrompt(), ui.input_buffer);
        LCD_PadLine(line);
        return;
    }
    else if (!sensor->sensor_valid && sensor->last_update_tick == 0U)
        message = "Waiting Sensor";
    else
        message = "Normal";

    (void)snprintf(line, LCD_COLS + 1U, "%s", message);
    LCD_PadLine(line);
}

/* Redraw only changed lines: no LCD_Clear() inside the loop. */
static void LCD_Update(const SensorData_t *sensor,
                       const SystemStatus_t *sys)
{
    static char previous_line1[LCD_COLS + 1U] = "";
    static char previous_line2[LCD_COLS + 1U] = "";
    char line1[LCD_COLS + 1U] = {0};
    char line2[LCD_COLS + 1U] = {0};

    LCD_BuildLine1(line1, sensor, sys);
    LCD_BuildLine2(line2, sensor, sys);

    if (strcmp(previous_line1, line1) != 0)
    {
        LCD_SetCursor(0U, 0U);
        LCD_SendString(line1);
        (void)strcpy(previous_line1, line1);
    }

    if (strcmp(previous_line2, line2) != 0)
    {
        LCD_SetCursor(1U, 0U);
        LCD_SendString(line2);
        (void)strcpy(previous_line2, line2);
    }
}

void LCDTask(void *argument)
{
    (void)argument;
    SensorData_t sensor_snapshot = {0};
    SystemStatus_t status_snapshot = { .mode = SYSTEM_MODE_AUTO };
    char key;

    LCD_Init();  /* Call LCD_Init here, or in main.c, but not both. */

    for (;;)
    {
        if (osMutexAcquire(MutexDataHandle, osWaitForever) == osOK)
        {
            sensor_snapshot = data;
            (void)osMutexRelease(MutexDataHandle);
        }

        if (osMutexAcquire(MutexStatusHandle, osWaitForever) == osOK)
        {
            status_snapshot = status;
            (void)osMutexRelease(MutexStatusHandle);
        }

        LCD_SyncManualScreen(&status_snapshot);

        while (osMessageQueueGet(KeyQueueHandle, &key, NULL, 0U) == osOK)
        {
            LCD_ProcessKey(key, &status_snapshot);
        }

        LCD_Update(&sensor_snapshot, &status_snapshot);
        osDelay(LCD_TASK_PERIOD_TICKS);
    }
}
