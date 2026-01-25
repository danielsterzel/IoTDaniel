#include "mqtt_topics.h"
#include <stdio.h>
#include <string.h>

void antiTheftTopicsInit(
    AntiTheftMqttTopics *t,
    const char *user,
    const char *device)
{
    strncpy(t->userId, user, sizeof(t->userId));
    strncpy(t->deviceId, device, sizeof(t->deviceId));

    snprintf(t->topicCommand, TOPIC_BUFFER_SIZE,
             "anti_theft/%s/%s/command", user, device);

    snprintf(t->topicStatus, TOPIC_BUFFER_SIZE,
             "anti_theft/%s/%s/status", user, device);

    snprintf(t->topicEvent, TOPIC_BUFFER_SIZE,
             "anti_theft/%s/%s/event", user, device);

    snprintf(t->topicDebug, TOPIC_BUFFER_SIZE,
             "anti_theft/%s/%s/debug", user, device);
}

const char *antiTheftBuildTopic(
    const AntiTheftMqttTopics *t,
    char *buffer,
    size_t bufferSize,
    const char *category,
    const char *subcategory)
{
    if (!subcategory)
    {
        snprintf(buffer, bufferSize,
                 "anti_theft/%s/%s/%s",
                 t->userId, t->deviceId, category);
    }
    else
    {
        snprintf(buffer, bufferSize,
                 "anti_theft/%s/%s/%s/%s",
                 t->userId, t->deviceId, category, subcategory);
    }
    return buffer;
}

/* ---------- helpers ---------- */

const char *mqttTopicCommand(const AntiTheftMqttTopics *t)
{
    return t->topicCommand;
}

const char *mqttTopicStatus(const AntiTheftMqttTopics *t)
{
    return t->topicStatus;
}

const char *mqttTopicEvent(const AntiTheftMqttTopics *t)
{
    return t->topicEvent;
}

const char *mqttTopicDebug(const AntiTheftMqttTopics *t)
{
    return t->topicDebug;
}
