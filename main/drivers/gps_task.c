#include "gps_task.h"
#include "gps.h"
#include "mqtt_mgr.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include "system/state_machine.h"

#define GPS_PUBLISH_INTERVAL_MS 5000

void gps_task(void *arg)
{
    gps_data_t gps;

    while (1)
    {
        if (state_machine_get_state() == STATE_LOCATE || state_machine_is_alarm_active())
        {
            ESP_LOGI(TAG, "CALING GPS LOGIC");
            if (gps_read(&gps) && gps.fix)
            {
                char json[128];
                snprintf(json, sizeof(json),
                         "{ \"lat\": %.6f, \"lon\": %.6f }",
                         gps.latitude,
                         gps.longitude);

                mqtt_publish_status(json);
                mqtt_publish_event(json);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(GPS_PUBLISH_INTERVAL_MS));
    }
}
