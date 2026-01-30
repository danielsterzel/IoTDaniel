import enum

class DeviceState(enum.Enum):
    ARMED = "ARMED"
    DISARMED = "DISARMED"
    LOCATE = "LOCATE"
    ALARM = "ALARM"