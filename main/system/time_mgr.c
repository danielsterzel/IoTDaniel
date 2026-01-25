#include "time_mgr.h"
#include "esp_sntp.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "TIME_MGR";

void time_mgr_init(void)
{
    setenv("TZ", "CET-1CEST,M3.5.0/2,M10.5.0/3", 1);
    tzset();

    ESP_LOGI(TAG, "Starting SNTP");

    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_setservername(1, "time.google.com");
    sntp_init();
}

bool time_mgr_is_valid(void)
{
    time_t now;
    time(&now);
    return now > 1700000000; 
}

time_t time_mgr_now(void)
{
    time_t now;
    time(&now);
    return now;
}

void time_mgr_get_local(struct tm *out)
{
    time_t now;
    time(&now);
    localtime_r(&now, out);
}
