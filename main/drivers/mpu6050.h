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
    mpu6050_dlpf_t dlpf;
} mpu6050_t;

typedef enum {
    MPU6050_INT_ACTIVE_LOW    = (1 << 7),
    MPU6050_INT_OPEN_DRAIN    = (1 << 6),
    MPU6050_INT_LATCH_EN      = (1 << 5),
    MPU6050_INT_CLEAR_ON_RD  = (1 << 4),
    MPU6050_FSYNC_ACTIVE_LOW = (1 << 3),
    MPU6050_FSYNC_INT_EN     = (1 << 2),
    MPU6050_I2C_BYPASS_EN    = (1 << 1),
} mpu6050_int_pin_cfg_t;

typedef enum {
    MPU6050_INT_DATA_RDY   = (1 << 0),
    MPU6050_INT_FIFO_OFLOW= (1 << 4),
    MPU6050_INT_I2C_MST   = (1 << 5),
    MPU6050_INT_PLL_RDY  = (1 << 6),
    MPU6050_INT_MOTION   = (1 << 7),
} mpu6050_int_source_t;

typedef enum {
    MPU6050_FIFO_TEMP   = (1 << 7),
    MPU6050_FIFO_XG     = (1 << 6),
    MPU6050_FIFO_YG     = (1 << 5),
    MPU6050_FIFO_ZG     = (1 << 4),
    MPU6050_FIFO_ACCEL = (1 << 3),
    MPU6050_FIFO_SLV2  = (1 << 2),
    MPU6050_FIFO_SLV1  = (1 << 1),
    MPU6050_FIFO_SLV0  = (1 << 0),
} mpu6050_fifo_source_t;

// Power management
esp_err_t mpu6050_set_cycle(mpu6050_t* mpu, bool enable);
esp_err_t mpu6050_set_temp_disable(mpu6050_t* mpu, bool disable);

// Standby masks for PWR_MGMT_2
typedef enum {
    MPU6050_STBY_XA = (1 << 7),
    MPU6050_STBY_YA = (1 << 6),
    MPU6050_STBY_ZA = (1 << 5),
    MPU6050_STBY_XG = (1 << 2),
    MPU6050_STBY_YG = (1 << 1),
    MPU6050_STBY_ZG = (1 << 0),
} mpu6050_standby_t;


// Self-test
typedef enum {
    MPU6050_ST_X = (1 << 0),
    MPU6050_ST_Y = (1 << 1),
    MPU6050_ST_Z = (1 << 2),
} mpu6050_selftest_axis_t;


// I2C master
esp_err_t mpu6050_i2c_master_enable(mpu6050_t* mpu, bool enable);
esp_err_t mpu6050_i2c_master_config(mpu6050_t* mpu, uint8_t cfg);

esp_err_t mpu6050_i2c_slave0_config(mpu6050_t* mpu,
                                   uint8_t addr,
                                   uint8_t reg,
                                   uint8_t len,
                                   bool enable);

esp_err_t mpu6050_i2c_slave0_write_data(mpu6050_t* mpu, uint8_t data);

esp_err_t mpu6050_ext_sens_read(mpu6050_t* mpu, uint8_t* buf, size_t len);

esp_err_t mpu6050_selftest_read_codes(mpu6050_t* mpu,
                                     uint8_t* st_x,
                                     uint8_t* st_y,
                                     uint8_t* st_z,
                                     uint8_t* st_a);

esp_err_t mpu6050_selftest_enable_gyro(mpu6050_t* mpu, uint8_t axes, bool enable);
esp_err_t mpu6050_selftest_enable_accel(mpu6050_t* mpu, uint8_t axes, bool enable);

esp_err_t mpu6050_set_standby(mpu6050_t* mpu, uint8_t mask);


esp_err_t mpu6050_fifo_select_sources(mpu6050_t* mpu, uint8_t mask);
esp_err_t mpu6050_fifo_enable(mpu6050_t* mpu, bool enable);
esp_err_t mpu6050_fifo_reset(mpu6050_t* mpu);
esp_err_t mpu6050_fifo_get_count(mpu6050_t* mpu, uint16_t* count);
esp_err_t mpu6050_fifo_read(mpu6050_t* mpu, uint8_t* buf, size_t len);
esp_err_t mpu6050_update_bits(mpu6050_t* mpu, uint8_t reg, uint8_t mask, uint8_t value);

esp_err_t mpu6050_int_pin_config(mpu6050_t* mpu, uint8_t flags);
esp_err_t mpu6050_int_enable(mpu6050_t* mpu, uint8_t mask);
esp_err_t mpu6050_int_disable(mpu6050_t* mpu, uint8_t mask);
esp_err_t mpu6050_int_status(mpu6050_t* mpu, uint8_t* status);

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

// Motion / Free-fall / Zero-motion
esp_err_t mpu6050_set_motion_threshold(mpu6050_t* mpu, uint8_t thr);
esp_err_t mpu6050_set_motion_duration(mpu6050_t* mpu, uint8_t dur);

esp_err_t mpu6050_set_zero_motion_threshold(mpu6050_t* mpu, uint8_t thr);
esp_err_t mpu6050_set_zero_motion_duration(mpu6050_t* mpu, uint8_t dur);

esp_err_t mpu6050_set_freefall_threshold(mpu6050_t* mpu, uint8_t thr);
esp_err_t mpu6050_set_freefall_duration(mpu6050_t* mpu, uint8_t dur);

esp_err_t mpu6050_set_motion_detect_ctrl(mpu6050_t* mpu, uint8_t cfg);

bool mpu_is_awake(void);

#endif // MPU6050_h