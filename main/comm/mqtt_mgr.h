#ifndef MQTT_MGR_H
#define MQTT_MGR_H

#include <stdbool.h>

void mqtt_start();
void mqtt_publish_status(const char *payload);
void mqtt_publish_event(const char *payload);
void mqtt_stop(void);
bool mqtt_is_running(void);

#endif
