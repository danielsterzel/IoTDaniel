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

// #include "keypad_task.h"

#define I2C_SDA GPIO_NUM_21
#define I2C_SCL GPIO_NUM_22

static i2c_bus_t i2c_bus;

static const char* TAG = "APP_TEST";

static void test_task(void* arg)
{
    vTaskDelay(pdMS_TO_TICKS(5000));

    ESP_LOGW("TEST", "=== ARM system ===");
    state_machine_handle_command("ARM");

    vTaskDelay(pdMS_TO_TICKS(10000));

    ESP_LOGW("TEST", "=== go LOW POWER ===");
    state_machine_set_power_mode(POWER_LOW);

    vTaskDelay(pdMS_TO_TICKS(15000));

    ESP_LOGW("TEST", "=== GPS MODE ===");
    state_machine_set_power_mode(POWER_GPS);

    vTaskDelay(pdMS_TO_TICKS(15000));

    ESP_LOGW("TEST", "=== FULL POWER ===");
    state_machine_set_power_mode(POWER_FULL);

    vTaskDelay(pdMS_TO_TICKS(15000));

    ESP_LOGW("TEST", "=== DISARM ===");
    state_machine_handle_command("DISARM");

    vTaskDelete(NULL);
}


void app_main(void)
{
    state_machine_init();

    // state_machine_handle_command("ARM");

    // ble_server_init();
    wifi_manager_init();

    // battery_adc_init();
    gps_init();
    
    ESP_LOGI(TAG, "Initializing I2C bus");

    ESP_ERROR_CHECK(
        i2c_bus_init(&i2c_bus, I2C_SDA, I2C_SCL, 400000)
    );

    ESP_LOGI(TAG, "Initializing MPU6050");

    ESP_ERROR_CHECK(
        mpu6050_init(&mpu, i2c_bus.handle, MPU6050_I2C_ADDR)
    );

    uint8_t whoami = 0;
    ESP_ERROR_CHECK(mpu6050_whoami(&mpu, &whoami));
    ESP_LOGI(TAG, "MPU6050 WHOAMI = 0x%02X", whoami);

    // Start shock detection task
    xTaskCreate(
        mpu_shock_task,
        "mpu_shock_task",
        4096,
        &mpu,
        5,
        NULL
    );

    buzzer_init();
    dfplayer_init();
    alarm_task_start();
    xTaskCreate(power_task, "power_task", 2048, NULL, 5, NULL);
    xTaskCreate(
    test_task,
    "test_task",
    2048,
    NULL,
    1,
    NULL
);


    // vTaskDelay(pdMS_TO_TICKS(10000));
    // state_machine_handle_command("DISARM");

    // xTaskCreate(
    //     keypad_task,
    //     "keypad_task",
    //     4096,
    //     NULL,
    //     5,
    //     NULL
    // );
}
