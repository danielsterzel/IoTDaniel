#include "mpu6050.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include "system/state_machine.h"


#define MPU_REG_SMPLRT_DIV 0x19
#define MPU_REG_CONFIG 0x1A
#define MPU_REG_GYRO_CONFIG 0x1B
#define MPU_REG_ACCEL_CONFIG 0x1C
#define MPU_REG_WHO_AM_I 0x75
#define MPU_REG_PWR_MGMT_1 0x6B
#define MPU_REG_ACCEL_XOUT_H 0x3B

#define PWR_SLEEP_BIT 6
#define PWR_DEVICE_RESET_BIT 7

static esp_err_t mpu_write_reg(mpu6050_t *mpu,
                               uint8_t reg,
                               uint8_t value)
{
    uint8_t buf[2] = {reg, value};
    return i2c_master_transmit(mpu->dev, buf, sizeof(buf), -1);
}

static esp_err_t mpu_read_regs(mpu6050_t *mpu,
                               uint8_t start_reg,
                               uint8_t *buf,
                               size_t len)
{
    esp_err_t err;

    err = i2c_master_transmit(mpu->dev, &start_reg, 1, -1);
    if (err != ESP_OK)
        return err;

    return i2c_master_receive(mpu->dev, buf, len, -1);
}

static esp_err_t mpu_read_reg(mpu6050_t *mpu, uint8_t reg, uint8_t *val)
{
    return mpu_read_regs(mpu, reg, val, 1);
}

static int16_t be16(const uint8_t *b)
{
    return (int16_t)((b[0] << 8) | b[1]);
}

static float accel_lsb_per_g(mpu6050_accel_range_t r)
{
    switch (r) {
        case MPU6050_ACCEL_2G:  return 16384.0f;
        case MPU6050_ACCEL_4G:  return 8192.0f;
        case MPU6050_ACCEL_8G:  return 4096.0f;
        case MPU6050_ACCEL_16G: return 2048.0f;
        default: return 16384.0f;
    }
}

static float gyro_lsb_per_dps(mpu6050_gyro_range_t r)
{
    switch (r) {
        case MPU6050_GYRO_250DPS:  return 131.0f;
        case MPU6050_GYRO_500DPS:  return 65.5f;
        case MPU6050_GYRO_1000DPS: return 32.8f;
        case MPU6050_GYRO_2000DPS: return 16.4f;
        default: return 131.0f;
    }
}

esp_err_t mpu6050_init(mpu6050_t *mpu,
                       i2c_master_bus_handle_t bus,
                       uint8_t address)
{
    if (!mpu) return ESP_ERR_INVALID_ARG;

    memset(mpu, 0, sizeof(*mpu));
    mpu->address = address;

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = 400000
    };

    esp_err_t err = i2c_master_bus_add_device(bus, &dev_cfg, &mpu->dev);
    if (err != ESP_OK) return err;

    mpu->accel_range = MPU6050_ACCEL_2G;
    mpu->gyro_range  = MPU6050_GYRO_250DPS;

    err = mpu_write_reg(mpu, MPU_REG_PWR_MGMT_1, 0x00);
    if (err != ESP_OK) return err;
    vTaskDelay(pdMS_TO_TICKS(50));

    (void)mpu6050_set_clock_source(mpu, MPU6050_CLK_PLL_XGYRO);
    (void)mpu6050_set_dlpf(mpu, MPU6050_DLPF_44HZ);
    (void)mpu6050_set_sample_rate_hz(mpu, 100);
    (void)mpu6050_set_accel_range(mpu, MPU6050_ACCEL_2G);
    (void)mpu6050_set_gyro_range(mpu, MPU6050_GYRO_250DPS);

    return ESP_OK;

}

esp_err_t mpu6050_whoami(mpu6050_t* mpu, uint8_t* whoami)
{
    if (!mpu || !whoami) return ESP_ERR_INVALID_ARG;
    return mpu_read_reg(mpu, MPU_REG_WHO_AM_I, whoami);
}

esp_err_t mpu6050_reset(mpu6050_t* mpu)
{
    if (!mpu) return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_PWR_MGMT_1, &val);
    if (err != ESP_OK) return err;

    val |= (1u << PWR_DEVICE_RESET_BIT);
    err = mpu_write_reg(mpu, MPU_REG_PWR_MGMT_1, val);
    if (err != ESP_OK) return err;

    vTaskDelay(pdMS_TO_TICKS(100));
    return ESP_OK;
}

esp_err_t mpu6050_set_sleep(mpu6050_t* mpu, bool enable)
{
    if (!mpu) return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_PWR_MGMT_1, &val);
    if (err != ESP_OK) return err;

    if (enable) val |= (1u << PWR_SLEEP_BIT);
    else        val &= ~(1u << PWR_SLEEP_BIT);

    return mpu_write_reg(mpu, MPU_REG_PWR_MGMT_1, val);
}

esp_err_t mpu6050_set_clock_source(mpu6050_t* mpu, mpu6050_clock_source_t src)
{
    if (!mpu) return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_PWR_MGMT_1, &val);
    if (err != ESP_OK) return err;

    val = (val & ~0x07u) | (uint8_t)src;
    return mpu_write_reg(mpu, MPU_REG_PWR_MGMT_1, val);
}

esp_err_t mpu6050_set_accel_range(mpu6050_t* mpu, mpu6050_accel_range_t range)
{
    if (!mpu) return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_ACCEL_CONFIG, &val);
    if (err != ESP_OK) return err;

    val = (val & ~(0x03u << 3)) | ((uint8_t)range << 3);
    err = mpu_write_reg(mpu, MPU_REG_ACCEL_CONFIG, val);
    if (err == ESP_OK) mpu->accel_range = range;
    return err;
}

esp_err_t mpu6050_set_gyro_range(mpu6050_t* mpu, mpu6050_gyro_range_t range)
{
    if (!mpu) return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_GYRO_CONFIG, &val);
    if (err != ESP_OK) return err;

    val = (val & ~(0x03u << 3)) | ((uint8_t)range << 3);
    err = mpu_write_reg(mpu, MPU_REG_GYRO_CONFIG, val);
    if (err == ESP_OK) mpu->gyro_range = range;
    return err;
}

esp_err_t mpu6050_set_dlpf(mpu6050_t* mpu, mpu6050_dlpf_t dlpf)
{
    if (!mpu) return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_CONFIG, &val);
    if (err != ESP_OK) return err;

    val = (val & ~0x07u) | ((uint8_t)dlpf & 0x07u);
    return mpu_write_reg(mpu, MPU_REG_CONFIG, val);
}

esp_err_t mpu6050_set_sample_rate_hz(mpu6050_t* mpu, uint16_t rate_hz)
{
    if (!mpu) return ESP_ERR_INVALID_ARG;

    if (rate_hz == 0 || rate_hz > 1000) return ESP_ERR_INVALID_ARG;

    uint16_t div = (1000u / rate_hz);
    if (div == 0) div = 1;
    uint8_t smplrt_div = (uint8_t)(div - 1);

    return mpu_write_reg(mpu, MPU_REG_SMPLRT_DIV, smplrt_div);
}

esp_err_t mpu6050_read_raw(mpu6050_t *mpu,
                           mpu6050_raw_data_t *data)
{
    if (!mpu || !data)
        return ESP_ERR_INVALID_ARG;

    uint8_t buf[14];
    esp_err_t err = mpu_read_regs(mpu, MPU_REG_ACCEL_XOUT_H, buf, sizeof(buf));
    if (err != ESP_OK) return err;

    data->ax = be16(&buf[0]);
    data->ay = be16(&buf[2]);
    data->az = be16(&buf[4]);
    data->temp = be16(&buf[6]);
    data->gx = be16(&buf[8]);
    data->gy = be16(&buf[10]);
    data->gz = be16(&buf[12]);

    return ESP_OK;
}

esp_err_t mpu6050_read_scaled(mpu6050_t* mpu, mpu6050_scaled_data_t* out)
{
    if (!mpu || !out) return ESP_ERR_INVALID_ARG;

    mpu6050_raw_data_t r;
    esp_err_t err = mpu6050_read_raw(mpu, &r);
    if (err != ESP_OK) return err;

    const float a_lsb = accel_lsb_per_g(mpu->accel_range);
    const float g_lsb = gyro_lsb_per_dps(mpu->gyro_range);

    out->ax_g = r.ax / a_lsb;
    out->ay_g = r.ay / a_lsb;
    out->az_g = r.az / a_lsb;

    out->gx_dps = r.gx / g_lsb;
    out->gy_dps = r.gy / g_lsb;
    out->gz_dps = r.gz / g_lsb;
    out->temp_c = (r.temp / 340.0f) + 36.53f;

    return ESP_OK;
}