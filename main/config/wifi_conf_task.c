#include "wifi_conf_task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdbool.h>
#include "wifi_mgr.h"

#define CHECK_INTERVAL_MS 50
#define HOLD_TIME_MS 5000


void wifi_reset_button_task(void *arg)
{

    int held_ms = 0;
    bool triggered = false;

    gpio_set_direction(GPIO_NUM_0, GPIO_MODE_INPUT);
    gpio_pullup_en(GPIO_NUM_0);

    while (1)
    {
        if (gpio_get_level(GPIO_NUM_0) == 0)
        {
            held_ms += CHECK_INTERVAL_MS;

            if (held_ms >= HOLD_TIME_MS && !triggered)
            {
                triggered = true;
                ESP_LOGW("BTN", "Hold detected, requesting WiFi reconfig");

                wifi_manager_request_reconfig();
            }
        }
        else
        {
            held_ms = 0;
            triggered = false;
        }

        vTaskDelay(pdMS_TO_TICKS(CHECK_INTERVAL_MS));
    }
}
