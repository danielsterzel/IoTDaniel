#include "keypad_task.h"

#include "keypad.h"
#include "system/state_machine.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>

#define PIN_CODE "1234"

static const char* TAG = "[KEYPAD]";

void keypad_task(void *arg)
{
    char buffer[8] = {0};
    int idx = 0;

    keypad_init();
    ESP_LOGI(TAG, "Keypad ready");

    while (1)
    {
        char key = keypad_get_key();

        if (key)
        {
            ESP_LOGI(TAG, "Key pressed: %c", key);

            if (key == '*') {
                idx = 0;
                memset(buffer, 0, sizeof(buffer));
            }
            else if (key == '#') {
                if (strcmp(buffer, PIN_CODE) == 0) {
                    ESP_LOGW(TAG, "PIN OK → DISARM");
                    state_machine_handle_command("DISARM");
                } else {
                    ESP_LOGE(TAG, "PIN WRONG");
                }
                idx = 0;
                memset(buffer, 0, sizeof(buffer));
            }
            else if (idx < sizeof(buffer)-1) {
                buffer[idx++] = key;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
