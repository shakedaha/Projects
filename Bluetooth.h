#include "nrf.h"
#include "nrf_delay.h"
#include <stdint.h>
#include <string.h>
#include "SEGGER_RTT.h"

#define TX_PIN 29    // TX → HC-05 RX
#define RX_PIN 4     // RX ← HC-05 TX

void uart_gpio_init(void) ;
void uart_init(void) ;
void uart_send_blocking(const char *buf, size_t len);
 //uart_send_blocking((const char*)hello, sizeof(hello));
 void uart_receive_blocking(uint8_t *buf, size_t len);
