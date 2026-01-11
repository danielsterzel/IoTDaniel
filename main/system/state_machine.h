#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

typedef enum {
    STATE_DISARMED = 0,
    STATE_ARMED,
    STATE_LOCATE
} system_state_t;

void state_machine_init(void);
void state_machine_handle_command(const char* cmd);
system_state_t state_machine_get_state(void);
const char* state_machine_get_state_str(void);

#endif
