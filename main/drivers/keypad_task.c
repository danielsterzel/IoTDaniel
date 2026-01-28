#include "keypad_task.h"

#include "keypad.h"
#include "system/state_machine.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>
#include "buzzer.h"
#define PIN_CODE "1234"

static const char *TAG = "[KEYPAD]";

void keypad_task(void *arg)
{
    char buffer[8] = {0};
    int idx = 0;

    keypad_init();
    ESP_LOGI(TAG, "Keypad ready");

    while (1)
    {

        char key = keypad_get_key();

        if (key == '*')
        {
            idx = 0;
            memset(buffer, 0, sizeof(buffer));
            ESP_LOGI(TAG, "PIN cleared");
        }
        else if (key == '#')
        {
            if (strcmp(buffer, PIN_CODE) == 0)
            {
                if (state_machine_is_armed() || state_machine_is_alarm_active())
                {
                    ESP_LOGW(TAG, "PIN OK → DISARM");
                    state_machine_handle_command("DISARM");
                }
                else
                {
                    ESP_LOGW(TAG, "PIN OK → ARM");
                    state_machine_handle_command("ARM");
                }
            }
            else
            {
                ESP_LOGE(TAG, "PIN WRONG");
            }

            idx = 0;
            memset(buffer, 0, sizeof(buffer));
        }
        else if (key >= '0' && key <= '9')
        {
            if (idx < sizeof(buffer) - 1)
            {
                buffer[idx++] = key;
                ESP_LOGI(TAG, "PIN so far: %s", buffer);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
