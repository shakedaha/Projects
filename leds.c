#include <stdint.h>
#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "nrf_timer.h"
#include "nrf_ppi.h"
#include "nrf_gpiote.h"
#include "SEGGER_RTT.h"
#include "nrf.h"
#include "leds.h"

void disable_nfc_pins(void) {
    if ((NRF_UICR->NFCPINS & UICR_NFCPINS_PROTECT_Msk) != UICR_NFCPINS_PROTECT_Disabled << UICR_NFCPINS_PROTECT_Pos) {
        // Enable write to NVMC
        NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen;
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy);

        // Disable NFC protection
        NRF_UICR->NFCPINS = (UICR_NFCPINS_PROTECT_Disabled << UICR_NFCPINS_PROTECT_Pos);
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy);

        // Enable read-only again
        NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren;
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy);

        // Reset to apply changes
        NVIC_SystemReset();
    }
}

void leds_init(void) {
    nrf_gpio_cfg_output(LED1_PIN);
    nrf_gpio_cfg_output(LED2_PIN);
    nrf_gpio_cfg_output(LED3_PIN);
}

void led_yellow_ant_on(void)
{
  nrf_gpio_pin_set(LED2_PIN);
}

void led_yellow_ant_off(void)
{
  nrf_gpio_pin_clear(LED2_PIN);
}

void led_green_ant_on(void)
{
  nrf_gpio_pin_set(LED1_PIN);
}

void led_green_ant_off(void)
{
  nrf_gpio_pin_clear(LED1_PIN);
}

void led_yellow_on(void)
{
  nrf_gpio_pin_set(LED3_PIN);
}

void led_yellow_off(void)
{
  nrf_gpio_pin_clear(LED3_PIN);
}

