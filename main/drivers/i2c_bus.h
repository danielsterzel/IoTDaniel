#ifndef I2C_BUS_H
#define I2C_BUS_H

#include "driver/i2c_master.h"
#include "esp_err.h"

typedef struct
{
    i2c_master_bus_handle_t handle;
} i2c_bus_t;

esp_err_t i2c_bus_init(i2c_bus_t *bus,
                       int sda_gpio,
                       int scl_gpio,
                       uint32_t speed_hz);

#endif // I2C_BUS_H