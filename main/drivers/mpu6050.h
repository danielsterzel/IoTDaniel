#ifndef MPU6050_h
#define MPU6050_h

#include <stdint.h>
#include "driver/i2c_master.h"
#include "esp_err.h"
#include <stdbool.h>

#define MPU6050_I2C_ADDR 0x68

typedef enum
{
    MPU6050_CLK_INTERNAL = 0,
    MPU6050_CLK_PLL_XGYRO = 1,
    MPU6050_CLK_PLL_YGYRO = 2,
    MPU6050_CLK_PLL_ZGYRO = 3
} mpu6050_clock_source_t;

typedef enum
{
    MPU6050_ACCEL_2G = 0, // 16384 LSB/g
    MPU6050_ACCEL_4G = 1,
    MPU6050_ACCEL_8G = 2,
    MPU6050_ACCEL_16G = 3 // 2048
} mpu6050_accel_range_t;

typedef enum
{
    MPU6050_GYRO_250DPS = 0,  // 131 LSB/dps
    MPU6050_GYRO_500DPS = 1,  // 65.5
    MPU6050_GYRO_1000DPS = 2, // 32.8
    MPU6050_GYRO_2000DPS = 3, // 16.4
} mpu6050_gyro_range_t;

typedef enum
{
    MPU6050_DLPF_260HZ = 0,
    MPU6050_DLPF_184HZ = 1,
    MPU6050_DLPF_94HZ = 2,
    MPU6050_DLPF_44HZ = 3,
    MPU6050_DLPF_21HZ = 4,
    MPU6050_DLPF_10HZ = 5,
    MPU6050_DLPF_5HZ = 6,
} mpu6050_dlpf_t;

typedef struct
{
    int16_t ax, ay, az;
    int16_t temp;
    int16_t gx, gy, gz;
} mpu6050_raw_data_t;

typedef struct
{
    float ax_g, ay_g, az_g;
    float gx_dps, gy_dps, gz_dps;
    float temp_c;
} mpu6050_scaled_data_t;

typedef struct
{
    i2c_master_dev_handle_t dev;
    uint8_t address;
    mpu6050_accel_range_t accel_range;
    mpu6050_gyro_range_t gyro_range;
} mpu6050_t;

esp_err_t mpu6050_init(mpu6050_t *mpu,
                       i2c_master_bus_handle_t bus,
                       uint8_t address);

esp_err_t mpu6050_whoami(mpu6050_t *mpu, uint8_t *whoami);
esp_err_t mpu6050_reset(mpu6050_t *mpu);
esp_err_t mpu6050_set_sleep(mpu6050_t *mpu, bool enable);
esp_err_t mpu6050_set_clock_source(mpu6050_t *mpu, mpu6050_clock_source_t src);
esp_err_t mpu6050_set_accel_range(mpu6050_t *mpu, mpu6050_accel_range_t range);
esp_err_t mpu6050_set_gyro_range(mpu6050_t *mpu, mpu6050_gyro_range_t range);
esp_err_t mpu6050_set_dlpf(mpu6050_t *mpu, mpu6050_dlpf_t dlpf);
esp_err_t mpu6050_set_sample_rate_hz(mpu6050_t *mpu, uint16_t rate_hz);
esp_err_t mpu6050_read_raw(mpu6050_t *mpu,
                           mpu6050_raw_data_t *out);
esp_err_t mpu6050_read_scaled(mpu6050_t *mpu, mpu6050_scaled_data_t *out);

#endif // MPU6050_h