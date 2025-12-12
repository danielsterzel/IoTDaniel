#include "utils.h"
#include "esp_log.h"
#include "string.h"


static const char* TAG = "[BLE COMMAND]"
static DeviceStatus currentStatus = STATUS_DEVICE_DISARMED;

static void armSystem()
{
    if(currentStatus == STATUS_DEVICE_ARMED) 
    {
        ESP_LOGI(TAG, "Device already armed");
    }
    currentStatus = STATUS_DEVICE_ARMED;
    ESP_LOGI(TAG, "System armed");
}
static void disarmSystem()
{
    if(currentStatus == STATUS_DEVICE_DISARMED) 
    {
        ESP_LOGI(TAG, "Device already disarmed");
    }
    currentStatus = STATUS_DEVICE_DISARMED;
    ESP_LOGI(TAG, "System disarmed");
}
static void locateDevice()
{
    if(currentStatus == STATUS_DEVICE_LOCATE) 
    {
        ESP_LOGI(TAG, "Device is already pinging location");
    }
    currentStatus = STATUS_DEVICE_LOCATE;
    ESP_LOGI(TAG, "Locating device");
}

void commandDevice(const char* commandString)
{
    Command command = parseCommand(commandString);
    {
    switch(command)
        case CMD_INVALID:
            ESP_LOGE(TAG, "Invalid Command");
            break;
        case CMD_ARM:
            ESP_LOGI(TAG, "Arming device ...");
            armSystem();
            break;
        case CMD_DISARM:
            ESP_LOGI(TAG, "Disarming device ...");
            disarmSystem();
            break;
        case CMD_LOCATE:
            ESP_LOGI(TAG, "Locating device ...");
            break;
        default:
            ESP_LOGI(TAG, "Uknown command");
            break;
    }
}

Command parseCommand(const char* cmd)
{
    if (strcmp(cmd, "ARM") == 0) return CMD_ARM;
    else if (strcmp(cmd, "DISARM") == 0) return CMD_DISARM;
    else if (strcmp(cmd, "LOCATE") == 0) return CMD_LOCATE;
    return CMD_INVALID;
}
DeviceStatus getDeviceStatus()
{
    return currentStatus;
}

const char* parseDeviceStatus()
{
    switch(currentStatus){
        case STATUS_DEVICE_ARMED:
            return "DEVICE ARMED";
            break;
        case STATUS_DEVICE_DISARMED:
            return "DEVICE DISARMED";
            break;
        case STATUS_DEVICE_LOCATE:
            return "LOCATING DEVICE";
            break;
        default:
            return "UKNOWN";
            break;
    }

}