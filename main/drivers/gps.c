#include "gps.h"

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

#define GPS_UART UART_NUM_2
#define GPS_TX_PIN GPIO_NUM_17
#define GPS_RX_PIN GPIO_NUM_16
#define GPS_BAUDRATE 9600

#define BUFFER_SIZE 256

static const char *TAG = "[ GPS ]";

static bool gpsOn = false;
static bool gps_valid = false;

static gps_data_t last_fix;

static SemaphoreHandle_t gps_mutex;


void gps_enable(bool on)
{
    if (on && !gpsOn)
    {
        uart_config_t cfg = {
            .baud_rate = GPS_BAUDRATE,
            .data_bits = UART_DATA_8_BITS,
            .parity = UART_PARITY_DISABLE,
            .stop_bits = UART_STOP_BITS_1,
            .flow_ctrl = UART_HW_FLOWCTRL_DISABLE};

        uart_driver_install(GPS_UART, BUFFER_SIZE * 2, 0, 0, NULL, 0);
        uart_param_config(GPS_UART, &cfg);
        uart_set_pin(GPS_UART, GPS_TX_PIN, GPS_RX_PIN,
                     UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

        ESP_LOGI(TAG, "GPS ENABLED");
        gpsOn = true;
    }
    else if (!on && gpsOn)
    {
        uart_driver_delete(GPS_UART);
        ESP_LOGI(TAG, "GPS DISABLED");
        gpsOn = false;
    }
}

bool gps_is_on(void)
{
    return gpsOn;
}

static double parse_coord(const char *val, const char *dir)
{
    if (!val || !dir)
        return 0.0;

    double raw = atof(val);
    int deg = (int)(raw / 100);
    double min = raw - deg * 100;
    double coord = deg + min / 60.0;

    if (*dir == 'S' || *dir == 'W')
        coord *= -1;
    return coord;
}
void gps_init(void)
{
    gps_mutex = xSemaphoreCreateMutex();
    gps_enable(true); // false if start with low power
}

bool gps_read(gps_data_t *out)
{
    uint8_t data[BUFFER_SIZE];
    int len = uart_read_bytes(GPS_UART, data, BUFFER_SIZE - 1, pdMS_TO_TICKS(1000));
    if (len <= 0)
        return false;

    data[len] = '\0';

    char *line = strtok((char *)data, "\n");
    while (line)
    {
        if (strstr(line, "$GPRMC"))
        {
            char *tok;
            int idx = 0;

            char lat[16] = {0};
            char lat_dir[2] = {0};
            char lon[16] = {0};
            char lon_dir[2] = {0};
            char status = 'V';

            tok = strtok(line, ",");
            while (tok)
            {
                switch (idx)
                {
                case 2:
                    status = tok[0];
                    break;
                case 3:
                    snprintf(lat, sizeof(lat), "%s", tok);
                    break;
                case 4:
                    snprintf(lat_dir, sizeof(lat_dir), "%s", tok);
                    break;
                case 5:
                    snprintf(lon, sizeof(lon), "%s", tok);
                    break;
                case 6:
                    snprintf(lon_dir, sizeof(lon_dir), "%s", tok);
                    break;
                }
                tok = strtok(NULL, ",");
                idx++;
            }

            if (status != 'A')
                break;

            if (strlen(lat) < 4 || strlen(lon) < 5)
                break;

            out->latitude = parse_coord(lat, lat_dir);
            out->longitude = parse_coord(lon, lon_dir);
            out->fix = true;

            xSemaphoreTake(gps_mutex, portMAX_DELAY);
            last_fix = *out;
            gps_valid = true;
            xSemaphoreGive(gps_mutex);

            return true;
        }

        line = strtok(NULL, "\n");
    }

    return false;
}

bool gps_has_fix(void)
{
    return gps_valid;
}

bool gps_get_last_fix(gps_data_t *out)
{
    if (!gps_valid)
        return false;

    xSemaphoreTake(gps_mutex, portMAX_DELAY);
    *out = last_fix;
    xSemaphoreGive(gps_mutex);

    return true;
}
