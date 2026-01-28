#include "buzzer.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define BUZZER_GPIO GPIO_NUM_25
#define BUZZER_TIMER LEDC_TIMER_0
#define BUZZER_CH LEDC_CHANNEL_0

static const char *TAG = "[BUZZER]";

void buzzer_init(void)
{
    gpio_set_direction(BUZZER_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(BUZZER_GPIO, 1);
    ESP_LOGI(TAG, "PWM buzzer initialized on GPIO %d", BUZZER_GPIO);
}

void buzzer_start(int freq_hz)
{
    gpio_set_level(BUZZER_GPIO, 0);
    ESP_LOGW(TAG, "BUZZER ON (%d Hz)", freq_hz);
}

void buzzer_stop(void)
{
    gpio_set_level(BUZZER_GPIO, 1);

    ESP_LOGI(TAG, "BUZZER OFF");
}
