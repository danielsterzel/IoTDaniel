/*
GPIO: GPIO34
ADC: ADC1
Kanał: ADC_CHANNEL_6
Max napięcie baterii: 4.2 V
Dzielnik: 2:1 (100k / 100k – teoretycznie)
ESP-IDF: 5.x
Tryb: ADC oneshot
 */

#ifndef BATTERY_ADC_H
#define BATTERY_ADC_H

#include <stdbool.h>

void battery_adc_init(void);
float battery_adc_read_voltage(void);
#endif //BATTERY_ADC_H