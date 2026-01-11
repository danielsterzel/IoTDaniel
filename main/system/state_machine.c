#include "state_machine.h"
#include "esp_log.h"
#include <string.h>
#include "comm/mqtt_mgr.h"

static const char* TAG = "[STATE_MACHINE]";

static system_state_t currentState = STATE_DISARMED;
static bool alarm_active = false;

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
        ESP_LOGI(TAG, "System armed");
    }
    else if (strcmp(cmd, "DISARM") == 0) {
        currentState = STATE_DISARMED;
        alarm_active = false;
        ESP_LOGI(TAG, "System disarmed");
    }
    else if (strcmp(cmd, "LOCATE") == 0) {
        currentState = STATE_LOCATE;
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
