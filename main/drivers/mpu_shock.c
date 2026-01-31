#include "mpu6050.h"
#include "state_machine.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <math.h>
#include "mpu_config.h"


static bool rebase_needed = true;

#define ARM_GRACE_PERIOD_MS 3000

#define MPU_POLL_INTERVAL_MS 5

#define TRIGGER_COOLDOWN_MS 2000

static const char *TAG = "[ MPU_SHOCK ]";

void mpu_shock_task(void *arg)
{
    mpu6050_t *mpu = (mpu6050_t *)arg;
    mpu6050_scaled_data_t data;

    float prev_ax = 0.0f;
    float prev_ay = 0.0f;
    float prev_az = 0.0f;

    TickType_t last_trigger = 0;
    bool rebase_needed = true;

    ESP_LOGI(TAG, "MPU shock task started (±2g, jerk detection)");

    while (1)
    {
        float jerk_threshold = mpu_config_get().jerk_threshold_g;

        if (mpu6050_read_scaled(mpu, &data) != ESP_OK)
        {
            vTaskDelay(pdMS_TO_TICKS(MPU_POLL_INTERVAL_MS));
            continue;
        }

        if (!state_machine_is_armed())
        {
            rebase_needed = true;
            vTaskDelay(pdMS_TO_TICKS(MPU_POLL_INTERVAL_MS));
            continue;
        }

        if (state_machine_is_alarm_active())
        {
            vTaskDelay(pdMS_TO_TICKS(MPU_POLL_INTERVAL_MS));
            continue;
        }

        if (rebase_needed)
        {
            prev_ax = data.ax_g;
            prev_ay = data.ay_g;
            prev_az = data.az_g;
            rebase_needed = false;
            vTaskDelay(pdMS_TO_TICKS(MPU_POLL_INTERVAL_MS));
            continue;
        }

        TickType_t now = xTaskGetTickCount();
        if (now - state_machine_get_armed_time() <
            pdMS_TO_TICKS(ARM_GRACE_PERIOD_MS))
        {
            prev_ax = data.ax_g;
            prev_ay = data.ay_g;
            prev_az = data.az_g;
            vTaskDelay(pdMS_TO_TICKS(MPU_POLL_INTERVAL_MS));
            continue;
        }

        float dax = fabsf(data.ax_g - prev_ax);
        float day = fabsf(data.ay_g - prev_ay);
        float daz = fabsf(data.az_g - prev_az);

        prev_ax = data.ax_g;
        prev_ay = data.ay_g;
        prev_az = data.az_g;

        float jerk = fmaxf(dax, fmaxf(day, daz));

        ESP_LOGD(TAG, "jerk=%.3f", jerk);

        if (jerk > jerk_threshold &&
            (now - last_trigger) > pdMS_TO_TICKS(TRIGGER_COOLDOWN_MS))
        {
            last_trigger = now;
            ESP_LOGW(TAG, "SHOCK DETECTED jerk=%.2f", jerk);
            state_machine_trigger_alarm();
        }

        vTaskDelay(pdMS_TO_TICKS(MPU_POLL_INTERVAL_MS));
    }
}
