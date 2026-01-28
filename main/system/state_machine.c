#include "state_machine.h"
#include "esp_log.h"
#include <string.h>
#include "comm/mqtt_mgr.h"

#include "mpu6050.h"
#include "gps.h"
#include "../system/system_devices.h"
#include <stdio.h>
#include <inttypes.h>
#include "system/time_mgr.h"

static const char *TAG = "[STATE_MACHINE]";

static system_state_t currentState = STATE_DISARMED;
static bool alarm_active = false;

static power_mode_t powerMode = POWER_LOW;

static TickType_t armed_since = 0;

static void publish_status(void)
{
    char json[128];

    snprintf(json, sizeof(json),
             "{"
             "\"state\":\"%s\","
             "\"power\":\"%s\""
             "}",
             state_machine_get_state_str(),
             state_machine_get_power_str());

    mqtt_publish_status(json);
}



power_mode_t state_machine_get_power_mode(void)
{
    if (alarm_active)
        return POWER_GPS;
    return powerMode;
}

void state_machine_init(void)
{
    currentState = STATE_DISARMED;
    alarm_active = false;
    ESP_LOGI("SM", "init: alarm_active=%d addr=%p", alarm_active, &alarm_active);

}

void state_machine_handle_command(const char *cmd)
{
    if (strcmp(cmd, "ARM") == 0)
    {
        currentState = STATE_ARMED;
        alarm_active = false;
        powerMode = POWER_FULL;
        armed_since = xTaskGetTickCount();
        ESP_LOGI(TAG, "System armed");

        publish_status();
    }

    else if (strcmp(cmd, "DISARM") == 0)
    {
        currentState = STATE_DISARMED;
        alarm_active = false;
        powerMode = POWER_LOW;
        ESP_LOGI(TAG, "System disarmed (low power)");
        publish_status();
    }
    else if (strcmp(cmd, "LOCATE") == 0)
    {
        currentState = STATE_LOCATE;
        powerMode = POWER_GPS;
        ESP_LOGI(TAG, "Locating device");
        publish_status();
    }
    else
    {
        ESP_LOGW(TAG, "Unknown command: %s", cmd);
    }
}

void state_machine_trigger_alarm(void)
{
    if (alarm_active)
        return;

    gps_data_t fix;
    char json[256];

    time_t ts = 0;

    if (time_mgr_is_valid())
        ts = time_mgr_now();

    if (gps_get_last_fix(&fix))
    {
        snprintf(json, sizeof(json),
                 "{"
                 "\"event\":\"ALARM\","
                 "\"source\":\"MPU\","
                 "\"state\":\"%s\","
                 "\"lat\":%.6f,"
                 "\"lon\":%.6f,"
                 "\"ts\":%" PRId64
                 "}",
                 state_machine_get_state_str(),
                 fix.latitude,
                 fix.longitude,
                 (int64_t)ts);
    }
    else
    {
        snprintf(json, sizeof(json),
                 "{"
                 "\"event\":\"ALARM\","
                 "\"source\":\"MPU\","
                 "\"state\":\"%s\","
                 "\"gps\":\"NO_FIX\","
                 "\"ts\":%" PRId64
                 "}",
                 state_machine_get_state_str(),
                 (int64_t)ts);
    }

    mqtt_publish_event(json);

    if (currentState == STATE_ARMED)
    {
        alarm_active = true;
        ESP_LOGW(TAG, "ALARM ACTIVATED");
    }
}

void state_machine_clear_alarm(void)
{
    alarm_active = false;
    ESP_LOGI(TAG, "Alarm cleared");
}

bool state_machine_is_alarm_active(void)
{
    return alarm_active;
}

system_state_t state_machine_get_state(void)
{
    return currentState;
}

const char *state_machine_get_state_str(void)
{
    switch (currentState)
    {
    case STATE_ARMED:
        return "ARMED";
    case STATE_DISARMED:
        return "DISARMED";
    case STATE_LOCATE:
        return "LOCATE";
    default:
        return "UNKNOWN";
    }
}

const char *state_machine_get_power_str(void)
{
    switch (powerMode)
    {
    case POWER_LOW:
        return "LOW";
    case POWER_FULL:
        return "FULL";
    case POWER_GPS:
        return "GPS";
    default:
        return "UNKNOWN";
    }
}

void state_machine_set_power_mode(power_mode_t mode)
{
    powerMode = mode;
}

bool state_machine_is_armed(void)
{
    return currentState == STATE_ARMED;
}

TickType_t state_machine_get_armed_time(void)
{
    return armed_since;
}
