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
#include "esp_gatt_defs.h"

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// #define ANTI_THEFT_SERVICE_UUID 0x1234
// #define ANTI_THEFT_CHAR_UUID 0x5678

#define IMMEDIATE_ALERT_SERVICE_UUID 0x1802
#define ALERT_LEVEL_CHAR_UUID 0x2A06

#define BATTERY_SERVICE_UUID 0x180F
#define BATTERY_LEVEL_CHAR_UUID 0x2A19

#define TX_POWER_SERVICE_UUID 0x1804
#define TX_POWER_LEVEL_CHAR_UUID 0x2A07
#define BUTTON_SERVICE_UUID 0xFFE0
#define BUTTON_CHAR 0xFFE1
#define LED_GPIO GPIO_NUM_2

static const char *TAG = " [ BLE_CLIENT ] ";
static esp_bd_addr_t deviceAddress = {0};
static esp_gatt_if_t characteristicInterfaceGlobal = 0;
static uint16_t connectionIdGlobal;

static uint16_t alertStart, alertEnd;
static uint16_t batteryStart, batteryEnd;
static uint16_t txStart, txEnd;
static uint16_t buttonStart, buttonEnd;

static uint16_t buttonCccdHandle = 0;
static uint16_t alertCharHandle = 0;
static uint16_t batteryCharHandle = 0;
static uint16_t txPowerCharHandle = 0;
static uint16_t buttonHandle = 0;
static uint16_t batteryCccdHandle = 0; // 0x2902

static bool gattReady = false;
static bool connecting = false;
static bool buttonTaskStarted = false;

void buzzerTask(void *arg);
static void discoverChars(uint16_t start, uint16_t end);
static void discoverButtonCccd();

static void gapCallback(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param)
{
    switch (event)
    {
    case ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT:
        ESP_LOGI(TAG, "Scanning ...");
        esp_ble_gap_start_scanning(0); // 0 no time limit on scan
        break;
    case ESP_GAP_BLE_SCAN_RESULT_EVT:
        if (!gattReady)
        {
            ESP_LOGW(TAG, "GATTC not ready yet");
            return;
        }

        if (param->scan_rst.search_evt == ESP_GAP_SEARCH_INQ_RES_EVT)
        {
            uint8_t advNameLen = 0;
            uint8_t *advName = esp_ble_resolve_adv_data(
                param->scan_rst.ble_adv,
                ESP_BLE_AD_TYPE_NAME_CMPL,
                &advNameLen);

            if (advName && strstr((char *)advName, "iTAG") && !connecting)
            {
                connecting = true;
                memcpy(deviceAddress, param->scan_rst.bda, sizeof(esp_bd_addr_t));
                esp_ble_gap_stop_scanning();
                esp_ble_gattc_open(characteristicInterfaceGlobal, deviceAddress, BLE_ADDR_TYPE_PUBLIC, true);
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
    if (event == ESP_GATTC_REG_EVT)
    {
        ESP_LOGI(TAG, "REG evt, gattc_if=%d, app_id=%d", characteristicInterface, param->reg.app_id);
        gattReady = true;
        characteristicInterfaceGlobal = characteristicInterface;
        return;
    }
    ESP_LOGW(TAG, "GATTC event=%d", event);

    switch (event)
    {
    case ESP_GATTC_CONNECT_EVT:
        ESP_LOGI(TAG, "Connected with connection id: %d", param->connect.conn_id);
        break;
    case ESP_GATTC_CFG_MTU_EVT:
        ESP_LOGI(TAG, "MTU configured, mtu=%d", param->cfg_mtu.mtu);
        break;
    case ESP_GATTC_OPEN_EVT:
        if (param->open.status == ESP_GATT_OK)
        {
            connectionIdGlobal = param->open.conn_id;
            ESP_LOGI(TAG, "OPEN ok, conn_id = %d", param->open.status);
            esp_ble_gattc_search_service(characteristicInterface, connectionIdGlobal, NULL);
        }
        else
        {
            ESP_LOGE(TAG, "OPEN failed, status=%d", param->open.status);
            connecting = false;
            esp_ble_gap_start_scanning(0);
        }
        break;
    case ESP_GATTC_SEARCH_RES_EVT:
        esp_gatt_id_t *serviceId = &param->search_res.srvc_id;
        if (serviceId->uuid.len == ESP_UUID_LEN_16)
        {
            switch (serviceId->uuid.uuid.uuid16)
            {
            case IMMEDIATE_ALERT_SERVICE_UUID:
                alertStart = param->search_res.start_handle;
                alertEnd = param->search_res.end_handle;
                ESP_LOGI(TAG, "Immediate Alert service found");
                break;
            case BATTERY_SERVICE_UUID:
                batteryStart = param->search_res.start_handle;
                batteryEnd = param->search_res.end_handle;
                ESP_LOGI(TAG, "Battery service found");
                break;
            case TX_POWER_SERVICE_UUID:
                txStart = param->search_res.start_handle;
                txEnd = param->search_res.end_handle;
                ESP_LOGI(TAG, "Tx Power service found");
                break;
            case BUTTON_SERVICE_UUID:
                buttonStart = param->search_res.start_handle;
                buttonEnd = param->search_res.end_handle;
                ESP_LOGI(TAG, "BUTTON service found");
                break;
            }
        }
        break;

    case ESP_GATTC_SEARCH_CMPL_EVT:
    {
        ESP_LOGI(TAG, "Service discovery complete");

        discoverChars(alertStart, alertEnd);
        discoverChars(batteryStart, batteryEnd);
        discoverChars(txStart, txEnd);
        discoverChars(buttonStart, buttonEnd);
        if (buttonHandle != 0 && !buttonTaskStarted)
        {
            esp_ble_gattc_register_for_notify(characteristicInterfaceGlobal, deviceAddress, buttonHandle);
        }

        break;
    }

    case ESP_GATTC_READ_CHAR_EVT:

        if (param->read.handle == batteryCharHandle)
        {
            ESP_LOGI(TAG, "Battery level: %d%%", param->read.value[0]);
        }
        if (param->read.handle == txPowerCharHandle)
        {
            ESP_LOGI(TAG, "Tx power: %d dBM", (int8_t)param->read.value[0]);
        }

        break;
    case ESP_GATTC_REG_FOR_NOTIFY_EVT:
    {
        ESP_LOGI(TAG, "REG_FOR_NOTIFY status=%d handle=%d", param->reg_for_notify.status, param->reg_for_notify.handle);

        discoverButtonCccd();

        if (buttonCccdHandle != 0)
        {
            uint8_t cccd_en[2] = {0x01, 0x00};
            esp_ble_gattc_write_char_descr(
                characteristicInterfaceGlobal,
                connectionIdGlobal,
                buttonCccdHandle,
                sizeof(cccd_en),
                cccd_en,
                ESP_GATT_WRITE_TYPE_RSP,
                ESP_GATT_AUTH_REQ_NONE);
            ESP_LOGI(TAG, "CCCD written (notify enabled)");
        }
        else
        {
            ESP_LOGW(TAG, "CCCD not found for button");
        }
        break;
    }

    case ESP_GATTC_NOTIFY_EVT:
        if (param->notify.handle == batteryCharHandle)
        {
            uint8_t level = param->notify.value[0];

            ESP_LOGI(TAG, "Battery level: %d%%", level);

            gpio_set_level(LED_GPIO, 1);
            vTaskDelay(pdMS_TO_TICKS(1000));
            gpio_set_level(LED_GPIO, 0);
        }
        else if (param->notify.handle == buttonHandle)
        {
            gpio_set_level(LED_GPIO, 1);
            vTaskDelay(pdMS_TO_TICKS(1000));
            gpio_set_level(LED_GPIO, 0);
        }
        break;

    case ESP_GATTC_DISCONNECT_EVT:
        ESP_LOGW(TAG, "DISCONNECTED");
        connecting = false;
        esp_ble_gap_start_scanning(0);
        break;
    default:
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
        .scan_type = BLE_SCAN_TYPE_ACTIVE,
        .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
        .scan_filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
        .scan_interval = 0x50,
        .scan_window = 0x30,
        .scan_duplicate = BLE_SCAN_DUPLICATE_DISABLE,
    };
    ESP_ERROR_CHECK(esp_ble_gap_set_scan_params(&scanParams));
    gpio_config_t ioConfig = {
        .pin_bit_mask = 1ULL << LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE};
    gpio_config(&ioConfig);
    gpio_set_level(LED_GPIO, 0);
    ESP_LOGI(TAG, "Init done");
}
void buzzerTask(void *arg)
{
    while (1)
    {
        if (alertCharHandle != 0)
        {
            esp_ble_gattc_read_char(
                characteristicInterfaceGlobal,
                connectionIdGlobal,
                batteryCharHandle,
                ESP_GATT_AUTH_REQ_NONE);

            esp_ble_gattc_read_char(
                characteristicInterfaceGlobal,
                connectionIdGlobal,
                txPowerCharHandle,
                ESP_GATT_AUTH_REQ_NONE);

            uint8_t alertOn = 0x02;
            esp_ble_gattc_write_char(
                characteristicInterfaceGlobal,
                connectionIdGlobal,
                alertCharHandle,
                1,
                &alertOn,
                ESP_GATT_WRITE_TYPE_NO_RSP,
                ESP_GATT_AUTH_REQ_NONE);
            ESP_LOGI(TAG, "Buzzer ON");
            vTaskDelay(pdMS_TO_TICKS(1000));

            uint8_t alertOff = 0x00;

            esp_ble_gattc_write_char(
                characteristicInterfaceGlobal,
                connectionIdGlobal,
                alertCharHandle,
                1,
                &alertOff,
                ESP_GATT_WRITE_TYPE_NO_RSP,
                ESP_GATT_AUTH_REQ_NONE);

            ESP_LOGI(TAG, "Buzzer OFF");
        }

        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

static void discoverChars(uint16_t start, uint16_t end)
{
    uint16_t count = 0;

    esp_ble_gattc_get_attr_count(
        characteristicInterfaceGlobal,
        connectionIdGlobal,
        ESP_GATT_DB_CHARACTERISTIC,
        start,
        end,
        0,
        &count);

    ESP_LOGW(TAG, "Char count in service [%d - %d]: %d", start, end, count);

    if (count == 0)
    {
        return;
    }

    esp_gattc_char_elem_t *charElems =
        malloc(sizeof(esp_gattc_char_elem_t) * count);

    if (esp_ble_gattc_get_all_char(
            characteristicInterfaceGlobal,
            connectionIdGlobal,
            start,
            end,
            charElems,
            &count,
            0) == ESP_GATT_OK)
    {
        static bool buzzerTaskStarted = false;

        for (int i = 0; i < count; i++)
        {
            uint16_t uuid16 = charElems[i].uuid.uuid.uuid16;
            uint16_t handle = charElems[i].char_handle;

            ESP_LOGI(TAG, "Found char UUID: 0x%04X handle=%d", uuid16, handle);

            if (uuid16 == ALERT_LEVEL_CHAR_UUID)
            {
                alertCharHandle = handle;
                ESP_LOGI(TAG, "Alert characteristic ready");

                if (!buzzerTaskStarted)
                {
                    buzzerTaskStarted = true;
                    xTaskCreate(buzzerTask, "buzzerTask", 4096, NULL, 5, NULL);
                }
            }
            else if (uuid16 == BATTERY_LEVEL_CHAR_UUID)
            {
                batteryCharHandle = handle;
                ESP_LOGI(TAG, "Battery characteristic ready");
            }
            else if (uuid16 == TX_POWER_LEVEL_CHAR_UUID)
            {
                txPowerCharHandle = handle;
                ESP_LOGI(TAG, "Tx power characteristic ready");

                esp_ble_gattc_read_char(
                    characteristicInterfaceGlobal,
                    connectionIdGlobal,
                    txPowerCharHandle,
                    ESP_GATT_AUTH_REQ_NONE);
            }
            else if (uuid16 == BUTTON_CHAR)
            {
                buttonHandle = handle;
                ESP_LOGI(TAG, "Button characteristic ready");
            }
        }
    }

    free(charElems);
}

static void discoverButtonCccd()
{
    uint16_t count = 0;
    esp_ble_gattc_get_attr_count(
        characteristicInterfaceGlobal,
        connectionIdGlobal,
        ESP_GATT_DB_DESCRIPTOR,
        buttonHandle,
        buttonEnd,
        buttonHandle,
        &count);
    if (count == 0)
        return;
    ESP_LOGI(TAG, "Button descr count = %d", count);
    esp_gattc_descr_elem_t *descr =
        malloc(sizeof(esp_gattc_descr_elem_t) * count);

    esp_ble_gattc_get_all_descr(
        characteristicInterfaceGlobal,
        connectionIdGlobal,
        buttonHandle,
        descr,
        &count,
        0);

    for (int i = 0; i < count; i++)
    {
        if (descr[i].uuid.uuid.uuid16 == ESP_GATT_UUID_CHAR_CLIENT_CONFIG)
        {
            buttonCccdHandle = descr[i].handle;
            ESP_LOGI(TAG, "Button CCCD: %d", buttonCccdHandle);
        }
    }
    free(descr);
}
