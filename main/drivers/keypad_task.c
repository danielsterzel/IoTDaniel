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
        if (!state_machine_is_armed() &&
            !state_machine_is_alarm_active())
        {
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }

        char key = keypad_get_key();

        if (key)
        {

            // buzzer_start(3000);
            // vTaskDelay(pdMS_TO_TICKS(30));
            // buzzer_stop();
            ESP_LOGI(TAG, "Key pressed: %c", key);

            if (key == '*')
            {
                idx = 0;
                memset(buffer, 0, sizeof(buffer));
            }
            else if (key == '#')
            {
                if (strcmp(buffer, PIN_CODE) == 0)
                {
                    ESP_LOGW(TAG, "PIN OK → DISARM");
                    // buzzer_start(2500);
                    // vTaskDelay(pdMS_TO_TICKS(300));
                    // buzzer_stop();
                    state_machine_handle_command("DISARM");
                }
                else
                {
                    ESP_LOGE(TAG, "PIN WRONG");
                    // error sound
                    for (int i = 0; i < 3; i++)
                    {
                        // buzzer_start(1000);
                        // vTaskDelay(pdMS_TO_TICKS(100));
                        // buzzer_stop();
                        vTaskDelay(pdMS_TO_TICKS(100));
                    }
                }
                idx = 0;
                memset(buffer, 0, sizeof(buffer));
            }
            else if (idx < sizeof(buffer) - 1)
            {
                buffer[idx++] = key;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
