#include "nrf.h"
#include "nrf_delay.h"
#include <stdint.h>
#include <string.h>
#include "SEGGER_RTT.h"
#include "Bluetooth.h"

// Safe persistent message in flash/ROM
static const char message[] = "0\r\n";  // Sends: 0x30 0x0D 0x0A

static uint8_t hello[] = { 'H', 'E', 'L', 'L', 'O' , '\n'};
static uint8_t uart_buffer[1];

void uart_gpio_init(void) {
    NRF_P0->PIN_CNF[TX_PIN] = (GPIO_PIN_CNF_DIR_Output << GPIO_PIN_CNF_DIR_Pos)
                            | (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos)
                            | (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos)
                            | (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos)
                            | (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);

    NRF_P0->PIN_CNF[RX_PIN] = (GPIO_PIN_CNF_DIR_Input << GPIO_PIN_CNF_DIR_Pos)
                            | (GPIO_PIN_CNF_INPUT_Connect << GPIO_PIN_CNF_INPUT_Pos)
                            | (GPIO_PIN_CNF_PULL_Disabled << GPIO_PIN_CNF_PULL_Pos)
                            | (GPIO_PIN_CNF_DRIVE_S0S1 << GPIO_PIN_CNF_DRIVE_Pos)
                            | (GPIO_PIN_CNF_SENSE_Disabled << GPIO_PIN_CNF_SENSE_Pos);
}

void uart_init(void) {
    NRF_UARTE0->PSEL.TXD = TX_PIN;
    NRF_UARTE0->PSEL.RXD = RX_PIN;
    NRF_UARTE0->PSEL.CTS = 0xFFFFFFFF;
    NRF_UARTE0->PSEL.RTS = 0xFFFFFFFF;
    NRF_UARTE0->BAUDRATE = NRF_UARTE0->BAUDRATE  = UARTE_BAUDRATE_BAUDRATE_Baud9600;
    NRF_UARTE0->CONFIG = NRF_UARTE0->CONFIG = 0;
    NRF_UARTE0->ENABLE = UARTE_ENABLE_ENABLE_Enabled;
}

void uart_send_blocking(const char *buf, size_t len) {
    NRF_UARTE0->TXD.PTR = (uint32_t)buf;
    NRF_UARTE0->TXD.MAXCNT = len;
    NRF_UARTE0->EVENTS_ENDTX = 0;
    NRF_UARTE0->EVENTS_TXSTOPPED = 0;
    NRF_UARTE0->TASKS_STARTTX = 1;
    // Wait for transmission to complete
    while (NRF_UARTE0->EVENTS_ENDTX == 0);
    NRF_UARTE0->TASKS_STOPTX = 1;
    while (NRF_UARTE0->EVENTS_TXSTOPPED == 0); // Wait until TX fully stopped
    //SEGGER_RTT_printf(0, "Sending message: ");
    for (size_t i = 0; i < len; i++) {
        //SEGGER_RTT_printf(0, "0x%02X ,", buf[i]);
    }
    //SEGGER_RTT_printf(0, "%d", len);
    //SEGGER_RTT_printf(0, "\n");
}

void uart_receive_blocking(uint8_t *buf, size_t len) {
    NRF_UARTE0->RXD.PTR = (uint32_t)buf;
    NRF_UARTE0->RXD.MAXCNT = len;
    NRF_UARTE0->EVENTS_ENDRX = 0;
    NRF_UARTE0->TASKS_STARTRX = 1;
    while (NRF_UARTE0->EVENTS_ENDRX == 0); // Wait for reception to complete
    NRF_UARTE0->TASKS_STOPRX = 1;
    while (NRF_UARTE0->EVENTS_RXTO == 0);  // Wait until RX fully stopped (optional)
    NRF_UARTE0->EVENTS_RXTO = 0;           // Clear event
}