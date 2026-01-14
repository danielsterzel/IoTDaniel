#include "battery_adc.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"

#include "mpu6050.h"

#define BATTERY_ADC_CHANNEL ADC_CHANNEL_6   // GPIO34
#define BATTERY_ADC_UNIT    ADC_UNIT_1

#define ADC_ATTEN           ADC_ATTEN_DB_12
#define ADC_BITWIDTH        ADC_BITWIDTH_DEFAULT

#define VOLTAGE_DIVIDER_RATIO 2.0f
#define ADC_REF_VOLTAGE      3300  // mV

static const char* TAG = "[ BATTERY_ADC ]";

static adc_oneshot_unit_handle_t adc_handle;
static adc_cali_handle_t adc_cali_handle;
static bool cali_enabled = false;

// ---------- INIT ----------
void battery_adc_init(void)
{
    ESP_LOGI(TAG, "Initializing battery ADC");

    adc_oneshot_unit_init_cfg_t init_cfg = {
        .unit_id = BATTERY_ADC_UNIT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_cfg, &adc_handle));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(
        adc_handle,
        BATTERY_ADC_CHANNEL,
        &chan_cfg
    ));

    // ---------- LINE FITTING CALIBRATION ----------
    adc_cali_line_fitting_config_t cali_cfg = {
        .unit_id = BATTERY_ADC_UNIT,
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH,
    };

    if (adc_cali_create_scheme_line_fitting(&cali_cfg, &adc_cali_handle) == ESP_OK) {
        cali_enabled = true;
        ESP_LOGI(TAG, "ADC calibration enabled (line fitting)");
    } else {
        ESP_LOGW(TAG, "ADC calibration not supported");
    }
}

// ---------- READ ----------
float battery_adc_read_voltage(void)
{
    int raw = 0;
    ESP_ERROR_CHECK(adc_oneshot_read(
        adc_handle,
        BATTERY_ADC_CHANNEL,
        &raw
    ));

    int voltage_mv = 0;

    if (cali_enabled) {
        adc_cali_raw_to_voltage(adc_cali_handle, raw, &voltage_mv);
    } else {
        voltage_mv = (raw * ADC_REF_VOLTAGE) / 4095;
    }

    float voltage = (voltage_mv / 1000.0f) * VOLTAGE_DIVIDER_RATIO;

    ESP_LOGI(TAG, "Battery voltage: %.2f V", voltage);
    return voltage;
}
