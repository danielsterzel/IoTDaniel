#include "mpu_config.h"
#include "system_devices.h"
#include "esp_log.h"

static const char *TAG = "MPU_CFG";

static mpu_config_t current_cfg;

void mpu_apply_config(mpu6050_t *mpu, const mpu_config_t *cfg)
{
    current_cfg = *cfg;

    mpu6050_set_accel_range(mpu, cfg->accel_range);
    mpu6050_set_motion_threshold(mpu, cfg->motion_threshold);
    mpu6050_set_motion_duration(mpu, cfg->motion_duration);

    ESP_LOGI("MPU_CFG",
             "Apply config: range=%d thr=%u dur=%u jerk=%.2f",
             cfg->accel_range,
             cfg->motion_threshold,
             cfg->motion_duration,
             cfg->jerk_threshold_g);
}

void mpu_config_init(void)
{
    current_cfg.accel_range = MPU6050_ACCEL_2G;
    current_cfg.motion_threshold = 20;
    current_cfg.motion_duration = 5;
    current_cfg.jerk_threshold_g = 0.25f;

    mpu_apply_config(&mpu, &current_cfg);
}

mpu_config_t mpu_config_get(void)
{
    return current_cfg;
}
