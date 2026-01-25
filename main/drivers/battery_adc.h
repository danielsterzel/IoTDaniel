#ifndef BATTERY_ADC_H
#define BATTERY_ADC_H

#include <stdbool.h>

void battery_adc_init(void);
float battery_adc_read_voltage(void);
#endif // BATTERY_ADC_H