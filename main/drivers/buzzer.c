#include "buzzer.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define BUZZER_GPIO GPIO_NUM_25

static const char* TAG = "[BUZZER]";

void buzzer_init(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << BUZZER_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&cfg);
    gpio_set_level(BUZZER_GPIO, 0);

    ESP_LOGI(TAG, "Buzzer initialized on GPIO %d", BUZZER_GPIO);
}

void buzzer_on(void)
{
    gpio_set_level(BUZZER_GPIO, 1);
    ESP_LOGW(TAG, "BUZZER ON");
}

void buzzer_off(void)
{
    gpio_set_level(BUZZER_GPIO, 0);
    ESP_LOGI(TAG, "Buzzer off");
}
