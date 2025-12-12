#ifndef UTILS_H
#define UTILS_H

// to zmienię jak będę miał moje urządzenie

#define ANTI_THEFT_SERVICE_UUID 0x1234
#define ANTI_THEFT_CHAR_UUID    0x5678
#define ANTI_THEFT_NUM_HANDLES  10 // num of elements in service could be less 
                                   // depending on the device.


typedef enum {
    STATUS_DEVICE_ARMED = 0,
    STATUS_DEVICE_DISARMED,
    STATUS_DEVICE_LOCATE
} DeviceStatus;
typedef enum {
    CMD_INVALID = 0,
    CMD_ARM,
    CMD_DISARM,
    CMD_LOCATE
} Command;

Command parseCommand(const char* cmd);
DeviceStatus getDeviceStatus();
const char* parseDeviceStatus();
void commandDevice(const char* commandString); 
#endif // UTILS_H