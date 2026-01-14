#ifndef GPS_H
#define GPS_H

#include <stdbool.h>

typedef struct {
    double latitude;
    double longitude;
    bool fix;
} gps_data_t;
void gps_enable(bool on);
void gps_init(void);
bool gps_read(gps_data_t* out);
bool gps_is_on(void);

#endif
