#ifndef BLE_UTILS_H
#define BLE_UTILS_H

#include "esp_gatts_api.h"
#include <stdbool.h>

#define ANTI_THEFT_SERVICE_UUID 0x1234
#define ANTI_THEFT_CHAR_UUID    0x5678
#define ANTI_THEFT_NUM_HANDLES  10

void bleRegisterNotifyContext(
    esp_gatt_if_t gattsInterface,
    uint16_t connId,
    uint16_t charHandle
);

void bleSendNotify(const char* msg);
void bleSetNotifyEnabled(bool enabled);

#endif
