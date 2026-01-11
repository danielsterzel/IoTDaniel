#include "mqtt_mgr.h"
#include "mqtt_topics.h"
#include "state_machine.h"

#include "mqtt_client.h"
#include "esp_log.h"
#include <string.h>

#define USER_ID   "daniel"
#define DEVICE_ID "esp32"

static const char* TAG = "[ ANTI-THEFT MQTT ]";

static esp_mqtt_client_handle_t clientHandle = NULL;
static AntiTheftMqttTopics topicStruct;

// ---------- forward declarations ----------
static void mqttEventHandler(
    void *handlerArguments,
    esp_event_base_t base,
    int32_t eventId,
    void *eventData
);

// ---------- public ----------
void mqtt_start(void)
{
    antiTheftTopicsInit(&topicStruct, USER_ID, DEVICE_ID);

    esp_mqtt_client_config_t mqttConfig = {
        .broker.address.uri = "mqtt://172.20.10.10",
        .credentials.client_id = "anti_theft_device_01",
        .session.keepalive = 15
    };

    clientHandle = esp_mqtt_client_init(&mqttConfig);

    if (clientHandle == NULL) {
        ESP_LOGE(TAG, "Failed to create MQTT client");
        return;
    }

    esp_mqtt_client_register_event(
        clientHandle,
        ESP_EVENT_ANY_ID,
        mqttEventHandler,
        NULL
    );

    esp_mqtt_client_start(clientHandle);
}

// ---------- helpers ----------
void mqtt_publish_status(const char* payload)
{
    if (!clientHandle || !payload) return;

    char topic[TOPIC_BUFFER_SIZE];

    antiTheftBuildTopic(
        &topicStruct,
        topic,
        TOPIC_BUFFER_SIZE,
        "status",
        NULL
    );

    esp_mqtt_client_publish(
        clientHandle,
        topic,
        payload,
        0,
        1,
        0
    );

    ESP_LOGI(TAG, "Status published: %s", payload);
}

void mqtt_publish_event(const char* payload)
{
    if (!clientHandle || !payload) return;

    char topic[TOPIC_BUFFER_SIZE];
    antiTheftBuildTopic(
        &topicStruct,
        topic,
        TOPIC_BUFFER_SIZE,
        "event",
        NULL
    );

    esp_mqtt_client_publish(
        clientHandle,
        topic,
        payload,
        0,
        1,
        0
    );

    ESP_LOGI(TAG, "Event published: %s", payload);
}


// ---------- event handler ----------
static void mqttEventHandler(
    void *handlerArguments,
    esp_event_base_t base,
    int32_t eventId,
    void *eventData
)
{
    esp_mqtt_event_handle_t event = eventData;

    switch (eventId)
    {
    case MQTT_EVENT_CONNECTED:
    {
        ESP_LOGI(TAG, "MQTT connected");

        char commandTopic[TOPIC_BUFFER_SIZE];
        antiTheftBuildTopic(
            &topicStruct,
            commandTopic,
            TOPIC_BUFFER_SIZE,
            "command",
            NULL
        );

        esp_mqtt_client_subscribe(clientHandle, commandTopic, 1);
        ESP_LOGI(TAG, "Subscribed to: %s", commandTopic);
        break;
    }

    case MQTT_EVENT_DATA:
    {
        char expectedTopic[TOPIC_BUFFER_SIZE];
        antiTheftBuildTopic(
            &topicStruct,
            expectedTopic,
            TOPIC_BUFFER_SIZE,
            "command",
            NULL
        );

        if (event->topic_len != strlen(expectedTopic) ||
            strncmp(event->topic, expectedTopic, event->topic_len) != 0)
        {
            ESP_LOGW(TAG, "Ignoring topic: %.*s",
                     event->topic_len, event->topic);
            break;
        }

        char cmd[16];
        size_t len = event->data_len < sizeof(cmd) - 1
                   ? event->data_len
                   : sizeof(cmd) - 1;

        memcpy(cmd, event->data, len);
        cmd[len] = '\0';

        ESP_LOGI(TAG, "Received command: %s", cmd);

        state_machine_handle_command(cmd);

        mqtt_publish_status(state_machine_get_state_str());
        break;
    }

    default:
        break;
    }
}
