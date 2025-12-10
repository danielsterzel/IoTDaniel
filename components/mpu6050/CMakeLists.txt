cmake_minimum_required(VERSION 3.16)

idf_component_register(
    SRCS "mpu6050.c" "anti_theft_mqtt_client.c"
    INCLUDE_DIRS "."
    REQUIRES esp_event
)
