#include "state_machine.h"
#include "esp_log.h"

static const char* TAG = "[STATE_MACHINE]";
static system_state_t currentState = STATE_DISARMED;

void state_machine_init(void)
{
    currentState = STATE_DISARMED;
}

void state_machine_handle_command(const char* cmd)
{
    if (strcmp(cmd, "ARM") == 0) {
        currentState = STATE_ARMED;
        ESP_LOGI(TAG, "System armed");
    }
    else if (strcmp(cmd, "DISARM") == 0) {
        currentState = STATE_DISARMED;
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

system_state_t state_machine_get_state(void)
{
    return currentState;
}

const char* state_machine_get_state_str(void)
{
    switch (currentState) {
        case STATE_ARMED: return "ARMED";
        case STATE_DISARMED: return "DISARMED";
        case STATE_LOCATE: return "LOCATE";
        default: return "UNKNOWN";
    }
}
