#include "alarm_task.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "state_machine.h"
#include "buzzer.h"
#include "dfplayer.h"

static const char *TAG = "[ALARM_TASK]";

static void alarm_task(void *arg)
{
    bool was_active = false;

    while (1)
    {
        bool active = state_machine_is_alarm_active();

        if (active && !was_active)
        {
            ESP_LOGI(TAG, "alarm_active=%d was_active=%d", active, was_active);
            ESP_LOGW(TAG, "Alarm started");
            buzzer_start(2500);
            dfplayer_play_alarm(1);

            was_active = true;
        }
        else if (!active && was_active)
        {
            ESP_LOGI(TAG, "Alarm cleared");

            buzzer_stop();
            dfplayer_stop();

            was_active = false;
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void alarm_task_start(void)
{
    xTaskCreate(
        alarm_task,
        "alarm_task",
        2048,
        NULL,
        5,
        NULL);
}
