#include <stddef.h>

#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "i2c_bus.h"

#include "battery_adc.h"
#include "battery_adc_task.h"

#include "gps.h"
#include "gps_task.h"

#include "mpu6050.h"
#include "mpu_shock.h"

#include "buzzer.h"

#include "dfplayer.h"

#include "alarm_task.h"
#include "power_mgr.h"

#include "system_devices.h"

#include "state_machine.h"
#include "wifi_mgr.h"
#include "ble_server.h"
#include "esp_timer.h"
#include "mqtt_mgr.h"
#include "driver/gpio.h"
#include "gps_publish_task.h"

#include "wifi_conf_task.h"
// #include "keypad_task.h"

#define I2C_SDA GPIO_NUM_21
#define I2C_SCL GPIO_NUM_22

static i2c_bus_t i2c_bus;

static const char *TAG = "APP_TEST";

void app_main(void)
{
    ESP_LOGI("APP", "Starting anti-theft system");

    state_machine_init();

    wifi_manager_init();

    gpio_pullup_en(GPIO_NUM_21);
    gpio_pullup_en(GPIO_NUM_22);

    ESP_ERROR_CHECK(i2c_bus_init(&i2c_bus, I2C_SDA, I2C_SCL, 100000));
    ESP_ERROR_CHECK(mpu6050_init(&mpu, i2c_bus.handle, MPU6050_I2C_ADDR));

    gps_init();

    buzzer_init();
    // battery_adc_init();

    xTaskCreate(
        mpu_shock_task,
        "mpu_shock",
        4096,
        &mpu,
        6,
        NULL);

    xTaskCreate(
        gps_task,
        "gps_task",
        4096,
        NULL,
        5,
        NULL);
    xTaskCreate(
        wifi_reset_button_task,
        "wifi_reset_button_task",
        4096,
        NULL,
        5,
        NULL);

    xTaskCreate(
        power_task,
        "power_mgr",
        4096,
        NULL,
        4,
        NULL);

    xTaskCreate(
        gps_publish_task,
        "gps_publish",
        4096,
        NULL,
        4,
        NULL);

    alarm_task_start();

    ESP_LOGI("APP", "System started");

    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
