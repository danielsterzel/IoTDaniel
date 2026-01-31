#include "mqtt_mgr.h"
#include "mqtt_topics.h"
#include "state_machine.h"

#include "mqtt_client.h"
#include "mpu_config.h"
#include "system_devices.h"
#include "esp_log.h"
#include <string.h>

#include "esp_mac.h"
#include <stdio.h>
#include "cJSON.h"

static void get_device_mac(char *out)
{
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);

    sprintf(out,
            "%02X%02X%02X%02X%02X%02X",
            mac[0], mac[1], mac[2],
            mac[3], mac[4], mac[5]);
}

static const char *TAG = "[ ANTI-THEFT MQTT ]";

static esp_mqtt_client_handle_t clientHandle = NULL;
static AntiTheftMqttTopics topicStruct;

bool mqtt_running = false;

// ---------- forward declarations ----------
static void mqttEventHandler(
    void *handlerArguments,
    esp_event_base_t base,
    int32_t eventId,
    void *eventData);

// ---------- public ----------

bool mqtt_is_running(void)
{
    return mqtt_running;
}

void mqtt_start(void)
{
    if (mqtt_running)
        return;
    mqtt_running = true;

    char device_mac[13];
    get_device_mac(device_mac);
    antiTheftTopicsInit(&topicStruct, "", device_mac);

    esp_mqtt_client_config_t mqttConfig = {
        .broker.address.uri = "mqtt://192.168.40.41",
        .credentials.client_id = "anti_theft_device_01",
        .session.keepalive = 15};

    clientHandle = esp_mqtt_client_init(&mqttConfig);

    if (clientHandle == NULL)
    {
        ESP_LOGE(TAG, "Failed to create MQTT client");
        return;
    }

    esp_mqtt_client_register_event(
        clientHandle,
        ESP_EVENT_ANY_ID,
        mqttEventHandler,
        NULL);

    esp_mqtt_client_start(clientHandle);
}

void mqtt_stop(void)
{
    if (clientHandle)
    {
        esp_mqtt_client_stop(clientHandle);
        esp_mqtt_client_destroy(clientHandle);
        clientHandle = NULL;
    }
    mqtt_running = false;
}

// ---------- helpers ----------
void mqtt_publish_status(const char *payload)
{
    if (!clientHandle || !payload)
        return;

    char topic[TOPIC_BUFFER_SIZE];

    antiTheftBuildTopic(
        &topicStruct,
        topic,
        TOPIC_BUFFER_SIZE,
        "status",
        NULL);

    esp_mqtt_client_publish(
        clientHandle,
        topic,
        payload,
        0,
        1,
        0);

    ESP_LOGI(TAG, "Status published: %s", payload);
}

void mqtt_publish_event(const char *payload)
{
    if (!clientHandle || !payload)
        return;

    char topic[TOPIC_BUFFER_SIZE];
    antiTheftBuildTopic(
        &topicStruct,
        topic,
        TOPIC_BUFFER_SIZE,
        "event",
        NULL);

    esp_mqtt_client_publish(
        clientHandle,
        topic,
        payload,
        0,
        1,
        0);

    ESP_LOGI(TAG, "Event published: %s", payload);
}

// ---------- event handler ----------
static void mqttEventHandler(
    void *handlerArguments,
    esp_event_base_t base,
    int32_t eventId,
    void *eventData)
{
    esp_mqtt_event_handle_t event = eventData;

    switch (eventId)
    {
    case MQTT_EVENT_CONNECTED:
    {
        ESP_LOGI(TAG, "MQTT connected");

        char topic[TOPIC_BUFFER_SIZE];

        // command
        antiTheftBuildTopic(&topicStruct, topic, sizeof(topic), "command", NULL);
        esp_mqtt_client_subscribe(clientHandle, topic, 1);
        ESP_LOGI(TAG, "Subscribed to: %s", topic);

        // actuator/#
        antiTheftBuildTopic(&topicStruct, topic, sizeof(topic), "actuator", "#");
        esp_mqtt_client_subscribe(clientHandle, topic, 1);
        ESP_LOGI(TAG, "Subscribed to: %s", topic);

        // sensor/#
        antiTheftBuildTopic(&topicStruct, topic, sizeof(topic), "sensor", "#");
        esp_mqtt_client_subscribe(clientHandle, topic, 1);
        ESP_LOGI(TAG, "Subscribed to: %s", topic);

        break;
    }

    case MQTT_EVENT_DATA:
    {
        char topic[TOPIC_BUFFER_SIZE];
        memcpy(topic, event->topic, event->topic_len);
        topic[event->topic_len] = 0;

        char payload[256];
        size_t len = event->data_len < sizeof(payload) - 1 ? event->data_len : sizeof(payload) - 1;
        memcpy(payload, event->data, len);
        payload[len] = 0;

        ESP_LOGI(TAG, "MQTT RX %s => %s", topic, payload);

        // ---------- COMMAND ----------
        char expected[TOPIC_BUFFER_SIZE];
        antiTheftBuildTopic(&topicStruct, expected, sizeof(expected), "command", NULL);

        if (strcmp(topic, expected) == 0)
        {
            ESP_LOGI(TAG, "MQTT CMD ACCEPTED: %s", payload);
            state_machine_handle_command(payload);
            mqtt_publish_status(state_machine_get_state_str());
            break;
        }

        // ---------- ACTUATORS ----------
        if (strstr(topic, "/actuator/buzzer"))
        {
            if (strcmp(payload, "ON") == 0)
            {
                ESP_LOGI(TAG, "MQTT CMD ACCEPTED: %s", payload);

                state_machine_handle_command("BUZZER_ON");
            }
            else if (strcmp(payload, "OFF") == 0)
            {
                ESP_LOGI(TAG, "MQTT CMD ACCEPTED: %s", payload);

                state_machine_handle_command("BUZZER_OFF");
            }
        }
        else if (strstr(topic, "/actuator/dfplayer"))
        {
            if (strcmp(payload, "PLAY") == 0)
            {
                ESP_LOGI(TAG, "MQTT CMD ACCEPTED: %s", payload);

                state_machine_handle_command("ALARM_PLAY");
            }
            else if (strcmp(payload, "STOP") == 0)
            {
                state_machine_handle_command("ALARM_STOP");
                ESP_LOGI(TAG, "MQTT CMD ACCEPTED: %s", payload);
            }
        }

        // ---------- SENSORS / POWER ----------
        else if (strstr(topic, "/sensor/mpu"))
        {
            if (strcmp(payload, "SLEEP") == 0)
                state_machine_set_power_mode(POWER_LOW);

            else if (strcmp(payload, "WAKE") == 0)
                state_machine_set_power_mode(POWER_FULL);

            else if (strstr(topic, "/sensor/mpu/config"))
            {
                cJSON *root = cJSON_Parse(payload);
                if (!root)
                    break;

                mpu_config_t cfg = mpu_config_get();
                cJSON *range = cJSON_GetObjectItem(root, "accel_range");

                if (range && strcmp(range->valuestring, "4G") == 0)
                {
                    cfg.accel_range = MPU6050_ACCEL_4G;
                }
                cJSON *thr = cJSON_GetObjectItem(root, "motion_threshold");
                if (thr)
                    cfg.motion_threshold = thr->valueint;

                cJSON *dur = cJSON_GetObjectItem(root, "motion_duration");
                if (dur)
                    cfg.motion_duration = dur->valueint;
                    
                cJSON *jerk = cJSON_GetObjectItem(root, "jerk_threshold_g");
                if (jerk && cJSON_IsNumber(jerk))
                {
                    cfg.jerk_threshold_g = (float)jerk->valuedouble;
                    ESP_LOGI("MPU_CFG", "Set jerk_threshold_g = %.2f", cfg.jerk_threshold_g);
                }

                mpu_apply_config(&mpu, &cfg);

                cJSON_Delete(root);
            }
        }
        else if (strstr(topic, "/sensor/gps"))
        {
            if (strcmp(payload, "ON") == 0)
                state_machine_set_power_mode(POWER_GPS);
            else if (strcmp(payload, "OFF") == 0)
                state_machine_set_power_mode(POWER_LOW);
        }

        break;
    }

    default:
        break;
    }
}
