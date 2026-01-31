idf_component_register(
    SRCS
        "app_main.c"

        "comm/ble_server.c"
        "comm/mqtt_mgr.c"
        "comm/wifi_mgr.c"
        "comm/mqtt_topics.c"

        "utils/ble_utils.c"

        "system/state_machine.c"
        "system/power_mgr.c"
        "system/alarm_task.c"
        "system/system_devices.c"
        "system/time_mgr.c"
        
        "drivers/buzzer.c"
        "drivers/battery_adc.c"
        "drivers/mpu6050.c"
        "drivers/mpu_config.c"
        "drivers/battery_adc_task.c"
        "drivers/gps.c"
        "drivers/gps_task.c"
        "drivers/i2c_bus.c"
        "drivers/mpu_shock.c"
        "drivers/dfplayer.c"
        "drivers/keypad.c"
        "drivers/keypad_task.c"
        "drivers/gps_publish_task.c"
        "config/wifi_conf_task.c"

    INCLUDE_DIRS
        "."
        "comm"
        "utils"
        "system"
        "drivers"
        "config"
        "include"

    REQUIRES
        esp_adc
        driver
        esp_common
        freertos
        nvs_flash
        esp_wifi
        mqtt
        bt
        esp_http_server
    PRIV_REQUIRES
        json
)
