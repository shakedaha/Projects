#include <stdint.h>
#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "nrf_timer.h"
#include "nrf_ppi.h"
#include "nrf_gpiote.h"
#include "SEGGER_RTT.h"
#include "nrf.h"


#define LED1_PIN NRF_GPIO_PIN_MAP(0, 9)   //Green LED (NFC)
#define LED2_PIN NRF_GPIO_PIN_MAP(0, 10)  //Yellow LED (NFC)
#define LED3_PIN NRF_GPIO_PIN_MAP(1, 11)  //Yellow LED (NO NFC)

void disable_nfc_pins(void);
void leds_init(void);
void led_yellow_ant_on(void);
void led_yellow_ant_off(void);
void led_green_ant_on(void);
void led_green_ant_off(void);
void led_yellow_on(void);
void led_yellow_off(void);

