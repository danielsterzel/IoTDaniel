#include "state_machine.h"
#include "esp_log.h"
#include <string.h>
#include "comm/mqtt_mgr.h"

#include "mpu6050.h"
#include "gps.h"
#include "../system/system_devices.h"


static const char* TAG = "[STATE_MACHINE]";

static system_state_t currentState = STATE_DISARMED;
static bool alarm_active = false;

static power_mode_t powerMode = POWER_LOW;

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
}

void state_machine_handle_command(const char* cmd)
{
    if (strcmp(cmd, "ARM") == 0) {
        currentState = STATE_ARMED;
        alarm_active = false;
        powerMode = POWER_FULL;
        ESP_LOGI(TAG, "System armed");
    }
    else if (strcmp(cmd, "DISARM") == 0) {
        currentState = STATE_DISARMED;
        alarm_active = false;
        powerMode = POWER_LOW;
        ESP_LOGI(TAG, "System disarmed (low power)");
    }
    else if (strcmp(cmd, "LOCATE") == 0) {
        currentState = STATE_LOCATE;
        powerMode = POWER_GPS;
        ESP_LOGI(TAG, "Locating device");
    }
    else {
        ESP_LOGW(TAG, "Unknown command: %s", cmd);
    }
}


void state_machine_handle_event(system_event_t ev)
{
    if (currentState == STATE_ARMED && ev == EVENT_SHOCK)
    {
        ESP_LOGE(TAG, "ALARM TRIGGERED (EVENT)");
        alarm_active = true;
    }
}

void state_machine_trigger_alarm(void)
{
     if (alarm_active)
        return;  
    mqtt_publish_event("{\"event\":\"ALARM\",\"source\":\"MPU\"}");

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

const char* state_machine_get_state_str(void)
{
    switch (currentState) {
        case STATE_ARMED:    return "ARMED";
        case STATE_DISARMED: return "DISARMED";
        case STATE_LOCATE:   return "LOCATE";
        default:             return "UNKNOWN";
    }
}

const char* state_machine_get_power_str(void)
{
    switch (powerMode) {
        case POWER_LOW:  return "LOW";
        case POWER_FULL: return "FULL";
        case POWER_GPS:  return "GPS";
        default:        return "UNKNOWN";
    }
}

void state_machine_set_power_mode(power_mode_t mode)
{
    powerMode = mode;
}

