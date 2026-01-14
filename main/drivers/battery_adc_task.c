#include "battery_adc.h"
#include "mqtt_mgr.h"
#include "state_machine.h"
#include "mpu6050.h"
#include "gps.h"


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>

#define BATTERY_PUBLISH_INTERVAL_MS 10000 // 10 sekund

void battery_adc_task(void *arg)
{
    while (1)
    {
        float voltage = battery_adc_read_voltage();

        char json[128];
        snprintf(json, sizeof(json),
                 "{ \"state\":\"%s\", \"power\":\"%s\", \"battery\":%.2f, \"mpu\":\"%s\", \"gps\":\"%s\" }",
                 state_machine_get_state_str(),
                 state_machine_get_power_str(),
                 voltage,
                 mpu_is_awake() ? "ON" : "SLEEP",
                 gps_is_on() ? "ON" : "OFF");

        mqtt_publish_status(json);

        vTaskDelay(pdMS_TO_TICKS(BATTERY_PUBLISH_INTERVAL_MS));
    }
}
