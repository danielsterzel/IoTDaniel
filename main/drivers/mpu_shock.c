#include "mpu6050.h"
#include "state_machine.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>
#include "esp_log.h"
#include "system_devices.h"


#define SHOCK_THRESHOLD_G 0.25f
#define MPU_POLL_INTERVAL_MS 50   // 20 Hz

static const char* TAG = "[ MPU_SHOCK ]";

static float accel_magnitude(const mpu6050_scaled_data_t* d)
{
    return sqrtf(
        d->ax_g * d->ax_g +
        d->ay_g * d->ay_g +
        d->az_g * d->az_g
    );
}

void mpu_shock_task(void* arg)
{
    mpu6050_t* mpu = (mpu6050_t*)arg;
    mpu6050_scaled_data_t data;

    while (1)
    {
        if (mpu6050_read_scaled(mpu, &data) == ESP_OK)
        {
            float mag = accel_magnitude(&data);

            if (mag > 1.0f +  SHOCK_THRESHOLD_G)
            {
                ESP_LOGW(TAG, "SHOCK DETECTED! |a| = %.2f g", mag);
                state_machine_trigger_alarm();
            }
        }

        vTaskDelay(pdMS_TO_TICKS(MPU_POLL_INTERVAL_MS));
    }
}
