#include "nvs_flash.h"

#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_ble_api.h"
#include "esp_gatts_api.h"
#include "utils.h"

static const char* TAG = "BLE_SERVER";

static uint16_t serviceHandle = 0;
static esp_gatts_if_t gattsInterfaceGlobal = 0; // saving interface

void bleAddService(esp_gatts_if_t interface); // fwd
void bleAddCharacteristic(uint16_t serviceHandleArg, uint16_t uuid,
    bool canRead,
    bool canWrite,
    bool canNotify); // fwd

void bleHandleWriteEvent(esp_ble_gatts_cb_param_t * param); // fwd
void bleHandleReadEvent(esp_ble_gatts_cb_param_t *param); // fwd


static void gattsEventHandler(esp_gatts_cb_event_t event,
    esp_gatt_if_t gattsInterface,
    esp_ble_gatts_cb_param_t *param)
{
    ESP_LOGI(TAG, "GATTS EVENT: %d (gattsInterface = %d)", event, gattsInterface);

    switch(event)
    {
        case ESP_GATTS_REG_EVT:
            gattsInterfaceGlobal = gattsInterface;
            bleAddService(gattsInterface);
            break;

        case ESP_GATTS_CREATE_EVT:
            serviceHandle = param->create.service_handle;
            ESP_LOGI(TAG, "Service created: hendle=%d", serviceHandle);

            bleAddCharacteristic(serviceHandle, ANTI_THEFT_CHAR_UUID,
            true, false, true);
            bleAddCharacteristic(serviceHandle, 0x1001, true, false, false);
            bleAddCharacteristic(serviceHandle, 0x1002, true, false, false);

            esp_ble_gatts_start_service(serviceHandle);
            break;
        case ESP_GATTS_WRITE_EVT:
            bleHandleWriteEvent(param)
            break;
        case ESP_GATTS_READ_EVT:
            bleHandleReadEvent(param);
            break;
        
    }
}

void app_main()
{
    ESP_LOGI(TAG, "BLE SERVER STACK INITIALIZATION");
    
    esp_err_t ret = nvs_flash_init();

    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) 
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    }

    // clearing memory allocated for classic BT
    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    // Initializing Bluetooth controller

    esp_bt_controller_config_t bluetoothConfig = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bluetoothConfig));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));

    // Intializing Bluetooth stack -> bluedroid
    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());

    // registering callback for GATT server
    ESP_ERROR_CHECK(esp_ble_gatts_register_callback(gattsEventHandler));

    // registering application
    ESP_ERROR_CHECK(esp_ble_gatts_app_register(0));
    // after this step GATT stack sends events

    ESP_LOGI(TAG, "Init done");
}

void bleAddService(esp_gatts_if_t interface)
{
    esp_gatts_srvc_id_t serviceId = 
    {
        .is_primary = true,
        .id = 
            {
                .inst_id = 0,
                .uuid = 
                    {
                        .len = ESP_UUID_LEN_16,
                        .uuid = {.uuid16 = ANTI_THEFT_SERVICE_UUID}
                    }
            }
    };
    esp_ble_gatts_create_service(interface, &serviceId, ANTI_THEFT_NUM_HANDLES);
    ESP_LOGI(TAG, "Requesting service creation");
}

void bleAddCharacteristic(uint16_t serviceHandle,
    uint16_t uuid,
    bool canRead,
    bool canWrite,
    bool canNotify)
{
    esp_bt_uuid_t characteristicUUID = 
    {
        .len = ESP_UUID_LEN_16,
        .uuid = {.uuid16 = uuid}
    };

    esp_gatt_char_prop_t properties = 0;
    if(canRead) properties |= ESP_GATT_CHAR_PROP_BIT_READ;
    if (canWrite) properties |= ESP_GATT_CHAR_PROP_BIT_WRITE;
    if (canNotify) properties |= ESP_GATT_CHAR_PROP_BIT_NOTIFY;

    uint16_t permissions = 0;
    if (canRead)  permissions |= ESP_GATT_PERM_READ;
    if (canWrite) permissions |= ESP_GATT_PERM_WRITE;

    esp_gatts_add_char(serviceHandle, 
        &characteristicUUID,
        permissions,
        properties,
        NULL,
        NULL
        );

    if (canNotify)
    {
        esp_bt_uuid_t cccdUuid = 
        {
            .len = ESP_UUID_LEN_16,
            .uuid = {.uuid16 = ESP_GATT_UUID_CHAR_CLIENT_CONFIG}
        };

        ESP_ERROR_CHECK(esp_ble_gatts_add_char_descr
            (
                serviceHandle,
                &cccdUuid,
                ESP_GATT_PERM_READ | ESP_GATT_PERM_WRITE,
                NULL, NULL
            ));
    }
}
void bleHandleWriteEvent(esp_ble_gatts_cb_param_t *param)
{
    ESP_LOGI(TAG, "WRITE EVENT handling with ID = %d", param->write.handle);

    uint8_t *data = param->write.value;
    uint16_t len = param->write.len;

    ESP_LOGI(TAG, "Data length: %d", len);
    
    char msg[50];

    if(len >= sizeof(msg)) len = sizeof(msg) - 1;

    memcpy(msg, param->write.value, len);
    msg[len] = '\0';
    ESP_LOGI(TAG, "Received write: %s", msg);

    commandDevice(msg);
}

void bleHandleReadEvent(esp_ble_gatts_cb_param_t *param)
{
    ESP_LOGI(TAG, "Read event from handle %d", param->read.handle);
    
    const char* statusString = parseDeviceStatus();

    esp_gatt_rsp_t response;
    memset(&response, 0, sizeof(response));

    response.attr_value.handle = param->read.handle;
    uint16_t len = strlen(statusString);

    if(len > ESP_GATT_MAX_ATTR_LEN) len = ESP_GATT_MAX_ATTR_LEN;

    response.attr_value.len = len;
    memcpy(response.attr_value.value, statusString, len);

    esp_ble_gatts_send_response(
        gattsInterfaceGlobal,
        param->read.conn_id,
        param->read.trans_id,
        ESP_GATT_OK,
        &response
    );
}