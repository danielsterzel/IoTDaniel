/**
 * 1. Scan for devices that advertise
 * 2. Finds the server via UUID
 * 3. Connects
 * 4. Service and char discovery
 * 5. READS
 * 6. WRITES (ARM, DISARM, LOCATE commands)
 * 7. Turns on Notify
 */

#include "esp_log.h"
#include <string.h>
#include "nvs_flash.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_ble_api.h"
#include "esp_gattc_api.h"


#define ANTI_THEFT_SERVICE_UUID 0x1234

static const char* TAG = " [ BLE_CLIENT ] ";
static esp_bd_addr_t deviceAddress = {0}; 
static bool targetFound = false;
static esp_gatt_if_t characteristicInterfaceGlobal = 0;
static uint16_t connectionIdGlobal = 0;
static uint16_t serviceStartHandle = 0;
static uint16_t serviceEndHandle = 0;
static uint16_t characteristicHandle = 0;
static bool gattReady = false;
static bool connecting = false;

void writeCommand(const char* command); 

static void gapCallback(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param)
{
    switch(event)
    {
        case ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT:
            ESP_LOGI(TAG, "Scanning ...");
            esp_ble_gap_start_scanning(0); // 0 no time limit on scan
            break;
        case ESP_GAP_BLE_SCAN_RESULT_EVT:
            if (!gattReady) {
                ESP_LOGW(TAG, "GATTC not ready yet");
                return;
                }
            
            if(param->scan_rst.search_evt == ESP_GAP_SEARCH_INQ_RES_EVT)
            {
                uint8_t uuidLen = 0;
                uint8_t* uuidPtr = esp_ble_resolve_adv_data(
                    param->scan_rst.ble_adv,
                    ESP_BLE_AD_TYPE_16SRV_CMPL, // full list of 16 bit uuid services 
                    &uuidLen
                );

                if(uuidPtr && uuidLen >= 2){
                    uint16_t uuid = uuidPtr[1] << 8 | uuidPtr[0];

                    if(uuid == ANTI_THEFT_SERVICE_UUID && !connecting)
                    {
                        connecting = true;
                        ESP_LOGI(TAG, "Found Anti theft device");
                        memcpy(deviceAddress, param->scan_rst.bda, sizeof(esp_bd_addr_t));
                        esp_ble_gap_stop_scanning();
                        esp_ble_gattc_open(characteristicInterfaceGlobal, deviceAddress, BLE_ADDR_TYPE_PUBLIC, true);
                    }
                }
            }
            break;
        default:
            break;
    }
}
static void characteristicCallback(esp_gattc_cb_event_t event, 
    esp_gatt_if_t characteristicInterface,
    esp_ble_gattc_cb_param_t *param)
{
    if(event == ESP_GATTC_REG_EVT)
    {
        gattReady = true;
        characteristicInterfaceGlobal = characteristicInterface;
        return;
    }

    switch(event)
    {
        case ESP_GATTC_CONNECT_EVT:
            connectionIdGlobal = param->connect.conn_id;
            ESP_LOGI(TAG, "Connected with connection id: %d", param->connect.conn_id);
            esp_ble_gattc_search_service(characteristicInterface, connectionIdGlobal, NULL);
            break;
        case ESP_GATTC_SEARCH_RES_EVT:
            esp_gatt_srvc_id_t* serviceId = &param->search_res.srvc_id;
            if (serviceId->id.uuid.len == ESP_UUID_LEN_16 &&
                serviceId->id.uuid.uuid.uuid16 == ANTI_THEFT_SERVICE_UUID)
                {
                    serviceStartHandle = param->search_res.start_handle;
                    serviceEndHandle   = param->search_res.end_handle;

                    ESP_LOGI(TAG, "Found AntiTheft service start=%d end=%d",
                            serviceStartHandle, serviceEndHandle);
                }
            break;
        case ESP_GATTC_SEARCH_CMPL_EVT:
            if(serviceStartHandle != 0 && serviceEndHandle != 0)
            {
                ESP_LOGI(TAG, "Service discovered");
                esp_ble_gattc_get_characteristic(
                    characteristicInterfaceGlobal,
                    connectionIdGlobal,
                    serviceStartHandle,
                    NULL
                );
            }
            break;

        case ESP_GATTC_GET_CHAR_EVT:
            characteristicHandle = param->get_char.char_handle;
            ESP_LOGI(TAG, "Found charecteristic with handle: %d", characteristicHandle);
            esp_ble_gattc_get_descr(
                characteristicInterfaceGlobal,
                connectionIdGlobal,
                characteristicHandle,
                NULL);
            break;

        case ESP_GATTC_GET_DESCR_EVT:
            if (param->get_descr.descr_id.uuid.len == ESP_UUID_LEN_16 &&
                param->get_descr.descr_id.uuid.uuid.uuid16 == ESP_GATT_UUID_CHAR_CLIENT_CONFIG)
            {
                uint16_t notify_en = 1;
                ESP_LOGI(TAG, "Enabling notify");

                esp_ble_gattc_write_char_descr(
                    characteristicInterfaceGlobal,
                    connectionIdGlobal,
                    param->get_descr.descr_handle,
                    sizeof(notify_en),
                    (uint8_t*)&notify_en,
                    ESP_GATT_WRITE_TYPE_RSP,
                    ESP_GATT_AUTH_REQ_NONE
                );
            }
            break;

        case ESP_GATTC_WRITE_DESCR_EVT:
            ESP_LOGI(TAG, "Notify enabled, sending ARM");
            writeCommand("ARM");
            break;
        case ESP_GATTC_NOTIFY_EVT:
            ESP_LOGI(TAG, "NOTIFY: %.*s",
                param->notify.value_len,
                param->notify.value);
            break;
        case ESP_GATTC_DISCONNECT_EVT:
                ESP_LOGW(TAG, "DISCONNECTED");
                connecting = false;
                esp_ble_gap_start_scanning(0);
                break;
    }
}

void app_main()
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));
    
    esp_bt_controller_config_t bluetoothConfig = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bluetoothConfig));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));

    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    ESP_ERROR_CHECK(esp_ble_gap_register_callback(gapCallback));
    ESP_ERROR_CHECK(esp_ble_gattc_register_callback(characteristicCallback));
    esp_ble_gattc_app_register(0);

    esp_ble_scan_params_t scanParams = {
        .scan_type          = BLE_SCAN_TYPE_ACTIVE,
        .own_addr_type      = BLE_ADDR_TYPE_PUBLIC,
        .scan_filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
        .scan_interval      = 0x50,
        .scan_window        = 0x30,
        .scan_duplicate     = BLE_SCAN_DUPLICATE_DISABLE,
    };
    ESP_ERROR_CHECK(esp_ble_gap_set_scan_params(&scanParams));
    ESP_LOGI(TAG, "Init done");
}

void writeCommand(const char* command)
{
    esp_ble_gattc_write_char(
        characteristicInterfaceGlobal,
        connectionIdGlobal,
        characteristicHandle,
        strlen(command),
        (uint8_t *) command,
        ESP_GATT_WRITE_TYPE_RSP,
        ESP_GATT_AUTH_REQ_NONE
    );
}