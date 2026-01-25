#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef enum {
    STATE_DISARMED = 0,
    STATE_ARMED,
    STATE_LOCATE
} system_state_t;

typedef enum {
    EVENT_NONE = 0,
    EVENT_SHOCK,
    EVENT_ARM,
    EVENT_DISARM
} system_event_t;

typedef enum {
    POWER_FULL,
    POWER_LOW,
    POWER_GPS
} power_mode_t;

power_mode_t state_machine_get_power_mode(void);
const char* state_machine_get_power_str(void);
void state_machine_set_power_mode(power_mode_t mode);

void state_machine_init(void);

void state_machine_handle_command(const char* cmd);
void state_machine_handle_event(system_event_t ev);

void state_machine_trigger_alarm(void);
void state_machine_clear_alarm(void);
bool state_machine_is_alarm_active(void);

system_state_t state_machine_get_state(void);
const char* state_machine_get_state_str(void);
bool state_machine_is_armed(void);
TickType_t state_machine_get_armed_time(void);

#endif // STATE_MACHINE_H
