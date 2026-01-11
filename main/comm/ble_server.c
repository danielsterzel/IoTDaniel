#include "ble_server.h"
#include "../utils/ble_utils.h"
#include "state_machine.h"

#include "nvs_flash.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "esp_log.h"
#include <string.h>

static const char* TAG = "[BLE_SERVER]";
static uint16_t notifyCharHandle = 0;
static uint16_t cccdHandle = 0;
static esp_gatt_if_t gattsInterfaceGlobal = 0;

static void bleHandleWrite(const char* msg)
{
    state_machine_handle_command(msg);
    bleSendNotify(state_machine_get_state_str());
}

static void gatts_cb(esp_gatts_cb_event_t event,
                     esp_gatt_if_t gatts_if,
                     esp_ble_gatts_cb_param_t *param)
{
    switch (event)
    {
        case ESP_GATTS_WRITE_EVT:
            if (param->write.handle == cccdHandle && param->write.len == 2) {
                uint16_t val = param->write.value[1] << 8 | param->write.value[0];
                bleSetNotifyEnabled(val == 1);
                return;
            }

            char buf[32];
            memcpy(buf, param->write.value, param->write.len);
            buf[param->write.len] = 0;
            bleHandleWrite(buf);
            break;

        case ESP_GATTS_CONNECT_EVT:
            bleRegisterNotifyContext(
                gatts_if,
                param->connect.conn_id,
                notifyCharHandle
            );
            break;

        default:
            break;
    }
}

void ble_server_init(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    esp_bt_controller_config_t cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));

    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    ESP_ERROR_CHECK(esp_ble_gatts_register_callback(gatts_cb));
    ESP_ERROR_CHECK(esp_ble_gatts_app_register(0));

    ESP_LOGI(TAG, "BLE server initialized");
}
