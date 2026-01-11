#include "dfplayer.h"

#include "driver/uart.h"
#include "esp_log.h"
#include "driver/gpio.h"

#define DF_UART        UART_NUM_1
#define DF_TX_PIN      GPIO_NUM_26
#define DF_RX_PIN      GPIO_NUM_27
#define DF_BAUDRATE    9600

static const char* TAG = "[ DFPLAYER ]";

static void dfplayer_send_cmd(uint8_t cmd, uint16_t param)
{
    uint8_t pkt[10] = {
        0x7E,       // start
        0xFF,       // version
        0x06,       // length
        cmd,
        0x00,       // no feedback
        (uint8_t)(param >> 8),
        (uint8_t)(param),
        0x00, 0x00, // checksum placeholder
        0xEF        // end
    };

    uint16_t checksum = 0;
    for (int i = 1; i < 7; i++)
        checksum += pkt[i];

    checksum = 0 - checksum;
    pkt[7] = checksum >> 8;
    pkt[8] = checksum;

    uart_write_bytes(DF_UART, pkt, sizeof(pkt));
}

void dfplayer_init(void)
{
    ESP_LOGI(TAG, "DFPlayer init (mock)");
    uart_config_t cfg = {
        .baud_rate = DF_BAUDRATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };

    uart_driver_install(DF_UART, 256, 0, 0, NULL, 0);
    uart_param_config(DF_UART, &cfg);
    uart_set_pin(DF_UART, DF_TX_PIN, DF_RX_PIN,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    ESP_LOGI(TAG, "DFPlayer initialized");
}

void dfplayer_play_alarm(uint16_t track)
{
    ESP_LOGW(TAG, "DFPlayer PLAY ALARM (mock)");
    dfplayer_send_cmd(0x03, track);
    ESP_LOGI(TAG, "ALERT %d", track);
}

void dfplayer_stop(void)
{
    ESP_LOGI(TAG, "DFPlayer STOP (mock)");
    dfplayer_send_cmd(0x16, 0);
    ESP_LOGI(TAG, "STOPPING ALERT");
}
