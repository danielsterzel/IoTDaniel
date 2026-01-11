#include "i2c_bus.h"

esp_err_t i2c_bus_init(i2c_bus_t* bus,
                       int sda_gpio,
                       int scl_gpio,
                       uint32_t speed_hz)
{
    if (!bus) return ESP_ERR_INVALID_ARG;

    i2c_master_bus_config_t cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = sda_gpio,
        .scl_io_num = scl_gpio,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };

    return i2c_new_master_bus(&cfg, &bus->handle);
}
