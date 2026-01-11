#ifndef MQTT_TOPICS_H
#define MQTT_TOPICS_H

#include <stddef.h>

#define TOPIC_BUFFER_SIZE 128

typedef struct {
    char userId[32];
    char deviceId[32];

    char topicCommand[TOPIC_BUFFER_SIZE];
    char topicStatus[TOPIC_BUFFER_SIZE];
    char topicEvent[TOPIC_BUFFER_SIZE];
    char topicDebug[TOPIC_BUFFER_SIZE];
} AntiTheftMqttTopics;

/**
 * Initialize all base topics:
 *  anti_theft/<user>/<device>/command
 *  anti_theft/<user>/<device>/status
 *  anti_theft/<user>/<device>/event
 *  anti_theft/<user>/<device>/debug
 */
void antiTheftTopicsInit(
    AntiTheftMqttTopics* t,
    const char* user,
    const char* device
);

/**
 * Build topic dynamically:
 *  anti_theft/<user>/<device>/<category>[/<subcategory>]
 */
const char* antiTheftBuildTopic(
    const AntiTheftMqttTopics* t,
    char* buffer,
    size_t bufferSize,
    const char* category,
    const char* subcategory
);

const char* mqttTopicCommand(const AntiTheftMqttTopics* t);
const char* mqttTopicStatus(const AntiTheftMqttTopics* t);
const char* mqttTopicEvent(const AntiTheftMqttTopics* t);
const char* mqttTopicDebug(const AntiTheftMqttTopics* t);

#endif
