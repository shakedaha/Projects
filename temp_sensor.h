#include "nrf.h"
#include "nrf_saadc.h"
#include "SEGGER_RTT.h"
#include "nrf_gpio.h"

#define VDD 3.3

void delay(int useconds);
void saadc_init(void);
int16_t read_adc_raw(void);
float convert_to_temperature(int16_t adc_raw);