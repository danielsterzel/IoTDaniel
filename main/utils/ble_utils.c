#include "ble_utils.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "[BLE_UTILS]";

static esp_gatt_if_t notifyInterface = 0;
static uint16_t notifyCharHandle = 0;
static uint16_t notifyConnectionId = 0;
static bool notifyEnabled = false;

void bleSetNotifyEnabled(bool enabled)
{
    notifyEnabled = enabled;
}

void bleRegisterNotifyContext(
    esp_gatt_if_t gattsInterface,
    uint16_t connId,
    uint16_t charHandle)
{
    notifyInterface = gattsInterface;
    notifyConnectionId = connId;
    notifyCharHandle = charHandle;

    ESP_LOGI(TAG, "Notify context registered");
}

void bleSendNotify(const char *msg)
{
    if (!notifyEnabled || notifyCharHandle == 0)
        return;

    esp_ble_gatts_send_indicate(
        notifyInterface,
        notifyConnectionId,
        notifyCharHandle,
        strlen(msg),
        (uint8_t *)msg,
        false);

    ESP_LOGI(TAG, "Notify sent: %s", msg);
}
