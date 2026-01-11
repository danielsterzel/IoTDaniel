#include <stddef.h>

#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "drivers/battery_adc.h"
#include "drivers/battery_adc_task.h"

#include "drivers/gps.h"
#include "drivers/gps_task.h"

#include "system/state_machine.h"
#include "comm/wifi_mgr.h"
#include "comm/ble_server.h"


void app_main(void)
{
    state_machine_init();
    ble_server_init();
    wifi_init();

    battery_adc_init();
    gps_init();

    float v = battery_adc_read_voltage();
    ESP_LOGI("MAIN", "Battery: %.2f V", v);

    xTaskCreate(
        battery_adc_task,
        "battery_adc_task",
        4096,
        NULL,
        5,
        NULL
    );
    xTaskCreate(
        gps_task,
        "gps_task",
        4096,
        NULL,
        5,
        NULL
    );
}
