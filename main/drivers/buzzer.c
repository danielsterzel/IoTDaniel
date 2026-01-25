#include "buzzer.h"
#include "driver/ledc.h"
#include "esp_log.h"

#define BUZZER_GPIO GPIO_NUM_25
#define BUZZER_TIMER LEDC_TIMER_0
#define BUZZER_CH LEDC_CHANNEL_0

static const char *TAG = "[BUZZER]";

void buzzer_init(void)
{
    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = BUZZER_TIMER,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .freq_hz = 2000,
        .clk_cfg = LEDC_AUTO_CLK};
    ledc_timer_config(&timer);

    ledc_channel_config_t ch = {
        .gpio_num = BUZZER_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = BUZZER_CH,
        .timer_sel = BUZZER_TIMER,
        .duty = 0,
        .hpoint = 0};
    ledc_channel_config(&ch);

    ESP_LOGI(TAG, "PWM buzzer initialized on GPIO %d", BUZZER_GPIO);
}

void buzzer_start(int freq_hz)
{
    ledc_set_freq(LEDC_LOW_SPEED_MODE, BUZZER_TIMER, freq_hz);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, BUZZER_CH, 512);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BUZZER_CH);

    ESP_LOGW(TAG, "BUZZER ON (%d Hz)", freq_hz);
}

void buzzer_stop(void)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, BUZZER_CH, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, BUZZER_CH);

    ESP_LOGI(TAG, "BUZZER OFF");
}
