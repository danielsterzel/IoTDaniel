#include "power_mgr.h"
#include "state_machine.h"
#include "../drivers/mpu6050.h"
#include "../drivers/gps.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "system_devices.h"

#include "../comm/wifi_mgr.h"
#include "../comm/mqtt_mgr.h"

void power_task(void *arg)
{
    power_mode_t last = -1;

    while (1)
    {
        power_mode_t now = state_machine_get_power_mode();

        if (state_machine_is_alarm_active())
        {
            mpu6050_set_sleep(&mpu, false);
            mpu6050_set_cycle(&mpu, false);
            gps_enable(true);
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

        // WiFi nie blokuje MPU – tylko GPS
        bool block_gps = wifi_is_connected() || mqtt_is_running();

        if (now != last)
        {
            if (now == POWER_FULL)
            {
                mpu6050_set_sleep(&mpu, false);
                mpu6050_set_cycle(&mpu, false);
                if (!block_gps) gps_enable(false);
            }
            else if (now == POWER_LOW)
            {
                // *** TO MUSI SIĘ WYKONAĆ ***
                mpu6050_set_motion_threshold(&mpu, 20);
                mpu6050_set_motion_duration(&mpu, 1);
                mpu6050_set_motion_detect_ctrl(&mpu, 0x15);
                mpu6050_set_cycle(&mpu, true);

                if (!block_gps) gps_enable(false);
            }
            else if (now == POWER_GPS)
            {
                mpu6050_set_sleep(&mpu, false);
                gps_enable(true);
            }

            last = now;
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
