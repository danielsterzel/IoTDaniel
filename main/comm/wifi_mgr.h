#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include "esp_err.h"
#include <stdbool.h>

esp_err_t wifi_manager_init(void);
esp_err_t wifi_manager_start_config_ap(void);
esp_err_t wifi_manager_save_credentials(const char *ssid,
                                        const char *password);
esp_err_t wifi_manager_clear_credentials(void);
void wifi_manager_reset(void);

/* status */
bool wifi_is_connected(void);

#endif
