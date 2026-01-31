#ifndef MPU_CONFIG_H
#define MPU_CONFIG_H

#include "mpu6050.h"

typedef struct {
    mpu6050_accel_range_t accel_range;
    uint8_t motion_threshold;
    uint8_t motion_duration;
    float jerk_threshold_g;
} mpu_config_t;

void mpu_config_init(void);
void mpu_apply_config(mpu6050_t *mpu, const mpu_config_t *cfg);
mpu_config_t mpu_config_get(void);

#endif 
