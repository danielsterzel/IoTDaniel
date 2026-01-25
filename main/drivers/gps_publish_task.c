#include "gps.h"
#include "state_machine.h"
#include "comm/mqtt_mgr.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <stdio.h>
#include "system/time_mgr.h"
#include <inttypes.h>


#define GPS_MQTT_INTERVAL_MS 5000

static const char *TAG = "[GPS_PUBLISH]";

void gps_publish_task(void *arg)
{
    gps_data_t fix;
    char json[256];

    while (1)
    {
        if (state_machine_is_alarm_active())
        {
            if (gps_has_fix() && gps_get_last_fix(&fix))
            {
                time_t ts = time_mgr_now();

                snprintf(json, sizeof(json),
                    "{"
                    "\"type\":\"GPS\","
                    "\"lat\":%.6f,"
                    "\"lon\":%.6f,"
                    "\"ts\":%" PRId64
                    "}",
                    fix.latitude,
                    fix.longitude,
                    (int64_t)ts
                );

                mqtt_publish_event(json);
                ESP_LOGI(TAG, "GPS published (lat=%.6f lon=%.6f)",
                         fix.latitude, fix.longitude);
            }
            else
            {
                ESP_LOGW(TAG, "No GPS fix yet");
            }
        }

        vTaskDelay(pdMS_TO_TICKS(GPS_MQTT_INTERVAL_MS));
    }
}
