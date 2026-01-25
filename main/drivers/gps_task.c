#include "gps_task.h"
#include "gps.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "system/state_machine.h"
#include "esp_log.h"

#define GPS_PUBLISH_INTERVAL_MS 1000

static const char *TAG = "[GPS_TASK]";

void gps_task(void *arg)
{
    gps_data_t tmp;

    while (1)
    {
        if (state_machine_get_state() == STATE_LOCATE || state_machine_is_alarm_active())
        {
            if (gps_read(&tmp))
            {
                // gps_read() już zapisał last_fix + czas + date + fix wewnątrz gps.c
            }
            else
            {
                ESP_LOGD(TAG, "No fix yet");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(GPS_PUBLISH_INTERVAL_MS));
    }
}
