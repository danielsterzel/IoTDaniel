#include "mpu6050.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

#define MPU_REG_SMPLRT_DIV 0x19
#define MPU_REG_CONFIG 0x1A
#define MPU_REG_GYRO_CONFIG 0x1B
#define MPU_REG_ACCEL_CONFIG 0x1C
#define MPU_REG_WHO_AM_I 0x75
#define MPU_REG_PWR_MGMT_1 0x6B
#define MPU_REG_ACCEL_XOUT_H 0x3B

#define MPU_REG_INT_PIN_CFG 0x37
#define MPU_REG_INT_ENABLE 0x38
#define MPU_REG_INT_STATUS 0x3A

#define MPU_REG_FIFO_EN 0x23
#define MPU_REG_USER_CTRL 0x6A
#define MPU_REG_FIFO_COUNT_H 0x72
#define MPU_REG_FIFO_R_W 0x74

#define MPU_REG_FF_THR 0x1D
#define MPU_REG_FF_DUR 0x1E
#define MPU_REG_MOT_THR 0x1F
#define MPU_REG_MOT_DUR 0x20
#define MPU_REG_ZRMOT_THR 0x21
#define MPU_REG_ZRMOT_DUR 0x22
#define MPU_REG_MOT_DETECT_CTRL 0x69

#define MPU_REG_SELF_TEST_X 0x0D
#define MPU_REG_SELF_TEST_Y 0x0E
#define MPU_REG_SELF_TEST_Z 0x0F
#define MPU_REG_SELF_TEST_A 0x10

#define MPU_REG_I2C_MST_CTRL 0x24
#define MPU_REG_I2C_SLV0_ADDR 0x25
#define MPU_REG_I2C_SLV0_REG 0x26
#define MPU_REG_I2C_SLV0_CTRL 0x27
#define MPU_REG_I2C_SLV0_DO 0x63
#define MPU_REG_EXT_SENS_DATA 0x49
#define MPU_REG_I2C_MST_STATUS 0x36

#define PWR_SLEEP_BIT 6
#define PWR_DEVICE_RESET_BIT 7

#define MPU_REG_PWR_MGMT_2 0x6C

static bool mpuAwake = true;

static esp_err_t mpu_write_reg(mpu6050_t *mpu, uint8_t reg, uint8_t val);
static esp_err_t mpu_read_reg(mpu6050_t *mpu, uint8_t reg, uint8_t *val);
static esp_err_t mpu_read_regs(mpu6050_t *mpu, uint8_t reg, uint8_t *buf, size_t len);

esp_err_t mpu6050_i2c_master_enable(mpu6050_t *mpu, bool enable)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    // USER_CTRL bit 5 = I2C_MST_EN
    return mpu6050_update_bits(mpu, MPU_REG_USER_CTRL,
                               (1 << 5),
                               enable ? (1 << 5) : 0);
}

esp_err_t mpu6050_i2c_master_config(mpu6050_t *mpu, uint8_t cfg)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_I2C_MST_CTRL, cfg);
}

esp_err_t mpu6050_i2c_slave0_config(mpu6050_t *mpu,
                                    uint8_t addr,
                                    uint8_t reg,
                                    uint8_t len,
                                    bool enable)
{
    if (!mpu || len > 15)
        return ESP_ERR_INVALID_ARG;

    esp_err_t err;
    err = mpu_write_reg(mpu, MPU_REG_I2C_SLV0_ADDR, addr);
    if (err != ESP_OK)
        return err;

    err = mpu_write_reg(mpu, MPU_REG_I2C_SLV0_REG, reg);
    if (err != ESP_OK)
        return err;

    uint8_t ctrl = (enable ? (1 << 7) : 0) | (len & 0x0F);
    return mpu_write_reg(mpu, MPU_REG_I2C_SLV0_CTRL, ctrl);
}

esp_err_t mpu6050_i2c_slave0_write_data(mpu6050_t *mpu, uint8_t data)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_I2C_SLV0_DO, data);
}

esp_err_t mpu6050_ext_sens_read(mpu6050_t *mpu, uint8_t *buf, size_t len)
{
    if (!mpu || !buf || len == 0 || len > 24)
        return ESP_ERR_INVALID_ARG;

    return mpu_read_regs(mpu, MPU_REG_EXT_SENS_DATA, buf, len);
}

esp_err_t mpu6050_set_motion_threshold(mpu6050_t *mpu, uint8_t thr)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_MOT_THR, thr);
}

esp_err_t mpu6050_set_motion_duration(mpu6050_t *mpu, uint8_t dur)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_MOT_DUR, dur);
}

esp_err_t mpu6050_set_zero_motion_threshold(mpu6050_t *mpu, uint8_t thr)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_ZRMOT_THR, thr);
}

esp_err_t mpu6050_set_zero_motion_duration(mpu6050_t *mpu, uint8_t dur)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_ZRMOT_DUR, dur);
}

esp_err_t mpu6050_set_freefall_threshold(mpu6050_t *mpu, uint8_t thr)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_FF_THR, thr);
}

esp_err_t mpu6050_set_freefall_duration(mpu6050_t *mpu, uint8_t dur)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_FF_DUR, dur);
}

esp_err_t mpu6050_set_motion_detect_ctrl(mpu6050_t *mpu, uint8_t cfg)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_MOT_DETECT_CTRL, cfg);
}

esp_err_t mpu6050_set_cycle(mpu6050_t *mpu, bool enable)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    if (enable)
        mpuAwake = true;
    // PWR_MGMT_1 bit 5 = CYCLE
    return mpu6050_update_bits(mpu, MPU_REG_PWR_MGMT_1,
                               (1 << 5),
                               enable ? (1 << 5) : 0);
}

esp_err_t mpu6050_set_temp_disable(mpu6050_t *mpu, bool disable)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    // PWR_MGMT_1 bit 3 = TEMP_DIS
    return mpu6050_update_bits(mpu, MPU_REG_PWR_MGMT_1,
                               (1 << 3),
                               disable ? (1 << 3) : 0);
}

esp_err_t mpu6050_set_standby(mpu6050_t *mpu, uint8_t mask)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    return mpu_write_reg(mpu, MPU_REG_PWR_MGMT_2, mask);
}

esp_err_t mpu6050_update_bits(mpu6050_t *mpu, uint8_t reg, uint8_t mask, uint8_t value)
{
    uint8_t v;
    esp_err_t err = mpu_read_reg(mpu, reg, &v);
    if (err != ESP_OK)
        return err;

    v = (v & ~mask) | (value & mask);
    return mpu_write_reg(mpu, reg, v);
}

esp_err_t mpu6050_fifo_select_sources(mpu6050_t *mpu, uint8_t mask)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_FIFO_EN, mask);
}

esp_err_t mpu6050_fifo_enable(mpu6050_t *mpu, bool enable)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    // USER_CTRL bit 6 = FIFO_EN
    return mpu6050_update_bits(mpu, MPU_REG_USER_CTRL,
                               (1 << 6),
                               enable ? (1 << 6) : 0);
}

esp_err_t mpu6050_fifo_reset(mpu6050_t *mpu)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    // USER_CTRL bit 2 = FIFO_RESET
    return mpu6050_update_bits(mpu, MPU_REG_USER_CTRL,
                               (1 << 2),
                               (1 << 2));
}

esp_err_t mpu6050_fifo_get_count(mpu6050_t *mpu, uint16_t *count)
{
    if (!mpu || !count)
        return ESP_ERR_INVALID_ARG;

    uint8_t buf[2];
    esp_err_t err = mpu_read_regs(mpu, MPU_REG_FIFO_COUNT_H, buf, 2);
    if (err != ESP_OK)
        return err;

    *count = ((uint16_t)buf[0] << 8) | buf[1];
    return ESP_OK;
}

esp_err_t mpu6050_fifo_read(mpu6050_t *mpu, uint8_t *buf, size_t len)
{
    if (!mpu || !buf || len == 0)
        return ESP_ERR_INVALID_ARG;
    return mpu_read_regs(mpu, MPU_REG_FIFO_R_W, buf, len);
}

esp_err_t mpu6050_int_pin_config(mpu6050_t *mpu, uint8_t flags)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    return mpu_write_reg(mpu, MPU_REG_INT_PIN_CFG, flags);
}

esp_err_t mpu6050_int_enable(mpu6050_t *mpu, uint8_t mask)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    uint8_t v;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_INT_ENABLE, &v);
    if (err != ESP_OK)
        return err;

    v |= mask;
    return mpu_write_reg(mpu, MPU_REG_INT_ENABLE, v);
}

esp_err_t mpu6050_int_disable(mpu6050_t *mpu, uint8_t mask)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    uint8_t v;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_INT_ENABLE, &v);
    if (err != ESP_OK)
        return err;

    v &= ~mask;
    return mpu_write_reg(mpu, MPU_REG_INT_ENABLE, v);
}

esp_err_t mpu6050_selftest_read_codes(mpu6050_t *mpu,
                                      uint8_t *st_x,
                                      uint8_t *st_y,
                                      uint8_t *st_z,
                                      uint8_t *st_a)
{
    if (!mpu || !st_x || !st_y || !st_z || !st_a)
        return ESP_ERR_INVALID_ARG;

    esp_err_t err;
    err = mpu_read_reg(mpu, MPU_REG_SELF_TEST_X, st_x);
    if (err != ESP_OK)
        return err;
    err = mpu_read_reg(mpu, MPU_REG_SELF_TEST_Y, st_y);
    if (err != ESP_OK)
        return err;
    err = mpu_read_reg(mpu, MPU_REG_SELF_TEST_Z, st_z);
    if (err != ESP_OK)
        return err;
    err = mpu_read_reg(mpu, MPU_REG_SELF_TEST_A, st_a);
    return err;
}

esp_err_t mpu6050_selftest_enable_gyro(mpu6050_t *mpu, uint8_t axes, bool enable)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    uint8_t mask = (1 << 7) | (1 << 6) | (1 << 5);
    uint8_t value = 0;

    if (enable)
    {
        if (axes & MPU6050_ST_X)
            value |= (1 << 7);
        if (axes & MPU6050_ST_Y)
            value |= (1 << 6);
        if (axes & MPU6050_ST_Z)
            value |= (1 << 5);
    }

    return mpu6050_update_bits(mpu, MPU_REG_GYRO_CONFIG, mask, value);
}

esp_err_t mpu6050_selftest_enable_accel(mpu6050_t *mpu, uint8_t axes, bool enable)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    uint8_t mask = (1 << 7) | (1 << 6) | (1 << 5);
    uint8_t value = 0;

    if (enable)
    {
        if (axes & MPU6050_ST_X)
            value |= (1 << 7);
        if (axes & MPU6050_ST_Y)
            value |= (1 << 6);
        if (axes & MPU6050_ST_Z)
            value |= (1 << 5);
    }

    return mpu6050_update_bits(mpu, MPU_REG_ACCEL_CONFIG, mask, value);
}

esp_err_t mpu6050_int_status(mpu6050_t *mpu, uint8_t *status)
{
    if (!mpu || !status)
        return ESP_ERR_INVALID_ARG;
    return mpu_read_reg(mpu, MPU_REG_INT_STATUS, status);
}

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
    switch (r)
    {
    case MPU6050_ACCEL_2G:
        return 16384.0f;
    case MPU6050_ACCEL_4G:
        return 8192.0f;
    case MPU6050_ACCEL_8G:
        return 4096.0f;
    case MPU6050_ACCEL_16G:
        return 2048.0f;
    default:
        return 16384.0f;
    }
}

static float gyro_lsb_per_dps(mpu6050_gyro_range_t r)
{
    switch (r)
    {
    case MPU6050_GYRO_250DPS:
        return 131.0f;
    case MPU6050_GYRO_500DPS:
        return 65.5f;
    case MPU6050_GYRO_1000DPS:
        return 32.8f;
    case MPU6050_GYRO_2000DPS:
        return 16.4f;
    default:
        return 131.0f;
    }
}

esp_err_t mpu6050_init(mpu6050_t *mpu,
                       i2c_master_bus_handle_t bus,
                       uint8_t address)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    mpuAwake = true;
    memset(mpu, 0, sizeof(*mpu));
    mpu->address = address;

    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = 400000};

    esp_err_t err = i2c_master_bus_add_device(bus, &dev_cfg, &mpu->dev);
    if (err != ESP_OK)
        return err;

    mpu->accel_range = MPU6050_ACCEL_2G;
    mpu->gyro_range = MPU6050_GYRO_250DPS;
    mpu->dlpf = MPU6050_DLPF_44HZ;

    err = mpu_write_reg(mpu, MPU_REG_PWR_MGMT_1, 0x00);
    if (err != ESP_OK)
        return err;
    vTaskDelay(pdMS_TO_TICKS(50));

    (void)mpu6050_set_clock_source(mpu, MPU6050_CLK_PLL_XGYRO);
    (void)mpu6050_set_dlpf(mpu, MPU6050_DLPF_44HZ);
    (void)mpu6050_set_sample_rate_hz(mpu, 100);
    (void)mpu6050_set_accel_range(mpu, MPU6050_ACCEL_2G);
    (void)mpu6050_set_gyro_range(mpu, MPU6050_GYRO_250DPS);

    return ESP_OK;
}

esp_err_t mpu6050_whoami(mpu6050_t *mpu, uint8_t *whoami)
{
    if (!mpu || !whoami)
        return ESP_ERR_INVALID_ARG;
    return mpu_read_reg(mpu, MPU_REG_WHO_AM_I, whoami);
}

esp_err_t mpu6050_reset(mpu6050_t *mpu)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;
    mpuAwake = false;
    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_PWR_MGMT_1, &val);
    if (err != ESP_OK)
        return err;

    val |= (1u << PWR_DEVICE_RESET_BIT);
    err = mpu_write_reg(mpu, MPU_REG_PWR_MGMT_1, val);
    if (err != ESP_OK)
        return err;

    vTaskDelay(pdMS_TO_TICKS(100));
    return ESP_OK;
}

esp_err_t mpu6050_set_sleep(mpu6050_t *mpu, bool enable)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    if (enable)
        mpuAwake = false;
    else
        mpuAwake = true;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_PWR_MGMT_1, &val);
    if (err != ESP_OK)
        return err;

    if (enable)
        val |= (1u << PWR_SLEEP_BIT);
    else
        val &= ~(1u << PWR_SLEEP_BIT);

    return mpu_write_reg(mpu, MPU_REG_PWR_MGMT_1, val);
}
bool mpu_is_awake(void)
{
    return mpuAwake;
}

esp_err_t mpu6050_set_clock_source(mpu6050_t *mpu, mpu6050_clock_source_t src)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_PWR_MGMT_1, &val);
    if (err != ESP_OK)
        return err;

    val = (val & ~0x07u) | (uint8_t)src;
    return mpu_write_reg(mpu, MPU_REG_PWR_MGMT_1, val);
}

esp_err_t mpu6050_set_accel_range(mpu6050_t *mpu, mpu6050_accel_range_t range)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_ACCEL_CONFIG, &val);
    if (err != ESP_OK)
        return err;

    val = (val & ~(0x03u << 3)) | ((uint8_t)range << 3);
    err = mpu_write_reg(mpu, MPU_REG_ACCEL_CONFIG, val);
    if (err == ESP_OK)
        mpu->accel_range = range;
    return err;
}

esp_err_t mpu6050_set_gyro_range(mpu6050_t *mpu, mpu6050_gyro_range_t range)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_GYRO_CONFIG, &val);
    if (err != ESP_OK)
        return err;

    val = (val & ~(0x03u << 3)) | ((uint8_t)range << 3);
    err = mpu_write_reg(mpu, MPU_REG_GYRO_CONFIG, val);
    if (err == ESP_OK)
        mpu->gyro_range = range;
    return err;
}

esp_err_t mpu6050_set_dlpf(mpu6050_t *mpu, mpu6050_dlpf_t dlpf)
{
    if (!mpu)
        return ESP_ERR_INVALID_ARG;

    uint8_t val = 0;
    esp_err_t err = mpu_read_reg(mpu, MPU_REG_CONFIG, &val);
    if (err != ESP_OK)
        return err;

    val = (val & ~0x07u) | ((uint8_t)dlpf & 0x07u);
    mpu->dlpf = dlpf;
    return mpu_write_reg(mpu, MPU_REG_CONFIG, val);
}

esp_err_t mpu6050_set_sample_rate_hz(mpu6050_t *mpu, uint16_t rate_hz)
{
    if (!mpu || rate_hz == 0)
        return ESP_ERR_INVALID_ARG;

    uint32_t base_rate;

    // Gyro output rate depends on DLPF

    if (mpu->dlpf == MPU6050_DLPF_260HZ)
        base_rate = 8000;
    else
        base_rate = 1000;

    if (rate_hz > base_rate)
        rate_hz = base_rate;

    uint16_t div = (base_rate / rate_hz);
    if (div == 0)
        div = 1;

    return mpu_write_reg(mpu, MPU_REG_SMPLRT_DIV, (uint8_t)(div - 1));
}

esp_err_t mpu6050_read_raw(mpu6050_t *mpu,
                           mpu6050_raw_data_t *data)
{
    if (!mpu || !data)
        return ESP_ERR_INVALID_ARG;

    uint8_t buf[14];
    esp_err_t err = mpu_read_regs(mpu, MPU_REG_ACCEL_XOUT_H, buf, sizeof(buf));
    if (err != ESP_OK)
        return err;

    data->ax = be16(&buf[0]);
    data->ay = be16(&buf[2]);
    data->az = be16(&buf[4]);
    data->temp = be16(&buf[6]);
    data->gx = be16(&buf[8]);
    data->gy = be16(&buf[10]);
    data->gz = be16(&buf[12]);

    return ESP_OK;
}

esp_err_t mpu6050_read_scaled(mpu6050_t *mpu, mpu6050_scaled_data_t *out)
{
    if (!mpu || !out)
        return ESP_ERR_INVALID_ARG;

    mpu6050_raw_data_t r;
    esp_err_t err = mpu6050_read_raw(mpu, &r);
    if (err != ESP_OK)
        return err;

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