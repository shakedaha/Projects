//***************************Gyro-SPI with Timer + PPI**************************//
#include <stdint.h>
#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "nrf_timer.h"
#include "nrf_ppi.h"
#include "nrf_gpiote.h"
#include "SEGGER_RTT.h"
#include "nrf.h"
#include "gyro.h"
#include "nrf_spim.h"



static int steps_cnt = 0;

void delay_timer_cycles(uint32_t us) {
    nrf_delay_us(us);
}

void spi_init_gyro(void) {
    // Configure pins
    NRF_SPIM0->PSEL.SCK  = PIN_SCK;
    NRF_SPIM0->PSEL.MOSI = PIN_MOSI;
    NRF_SPIM0->PSEL.MISO = PIN_MISO;
    // Frequency = 1 Mbps, CPOL = 0, CPHA = 0, MSB first
    NRF_SPIM0->FREQUENCY = SPIM_FREQUENCY_FREQUENCY_M1;
    NRF_SPIM0->CONFIG = (SPIM_CONFIG_ORDER_MsbFirst << SPIM_CONFIG_ORDER_Pos) |
                        (SPIM_CONFIG_CPHA_Leading << SPIM_CONFIG_CPHA_Pos) |
                        (SPIM_CONFIG_CPOL_ActiveHigh << SPIM_CONFIG_CPOL_Pos);
    NRF_SPIM0->ENABLE = SPIM_ENABLE_ENABLE_Enabled << SPIM_ENABLE_ENABLE_Pos;
    // Configure CS manually
    nrf_gpio_cfg_output(PIN_CS);
    nrf_gpio_pin_set(PIN_CS);  // Inactive HIGH
}

uint8_t spi_transfer_gyro(uint8_t tx) {
    uint8_t rx;

    NRF_SPIM0->TXD.PTR    = (uint32_t)&tx;
    NRF_SPIM0->TXD.MAXCNT = 1;
    NRF_SPIM0->RXD.PTR    = (uint32_t)&rx;
    NRF_SPIM0->RXD.MAXCNT = 1;

    NRF_SPIM0->EVENTS_END = 0;
    NRF_SPIM0->TASKS_START = 1;
    while (!NRF_SPIM0->EVENTS_END);
    NRF_SPIM0->EVENTS_END = 0;

    return rx;
}



void spi_write_byte_gyro(uint8_t byte) {
    spi_transfer_gyro(byte);
}

uint8_t spi_read_byte_gyro(void) {
    return spi_transfer_gyro(0xFF);  // dummy byte to clock in data
}



/*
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
*/

void disable_mag_block(void) {
    nrf_gpio_cfg_output(CS_M_PIN);
    nrf_gpio_pin_set(CS_M_PIN); // Force CS_M HIGH
}

/*
void spi_gpio_init_gyro(void) {
    nrf_gpio_cfg_output(PIN_SCK);
    nrf_gpio_cfg_output(PIN_MOSI);
    nrf_gpio_cfg_output(PIN_CS);
    nrf_gpio_cfg_input(PIN_MISO, NRF_GPIO_PIN_NOPULL);

    nrf_gpio_pin_set(PIN_CS);
    nrf_gpio_pin_set(PIN_SCK);
}


void spi_sck_pulse_gyro(void) {
    nrf_gpio_pin_clear(PIN_SCK);
    delay_timer_cycles(SPI_CLK_PERIOD_US);
    nrf_gpio_pin_set(PIN_SCK);
    delay_timer_cycles(SPI_CLK_PERIOD_US);
}

void spi_write_byte_gyro(uint8_t byte) {
    for (int8_t i = 7; i >= 0; i--) {
        nrf_gpio_pin_write(PIN_MOSI, (byte >> i) & 1);
        spi_sck_pulse_gyro();
    }
}

uint8_t spi_read_byte_gyro(void) {
    uint8_t result = 0;
    for (int8_t i = 7; i >= 0; i--) {
        spi_sck_pulse_gyro();
        if (nrf_gpio_pin_read(PIN_MISO)) {
            result |= (1 << i);
        }
    }
    return result;
}
*/



uint8_t lsm9ds1_read_reg(uint8_t reg) {
    uint8_t val;
    nrf_gpio_pin_clear(PIN_CS);
    spi_write_byte_gyro(reg | 0x80); // READ, single-byte
    val = spi_read_byte_gyro();
    nrf_gpio_pin_set(PIN_CS);
    return val;
}

void lsm9ds1_write_reg(uint8_t reg, uint8_t val) {
    nrf_gpio_pin_clear(PIN_CS);
    spi_write_byte_gyro(reg & 0x7F); // WRITE
    spi_write_byte_gyro(val);
    nrf_gpio_pin_set(PIN_CS);
}

void lsm9ds1_read_gyro_raw_manual(int16_t* x, int16_t* y, int16_t* z) {
    uint8_t xl = 0, xh = 0, yl = 0, yh = 0, zl = 0, zh = 0;

    nrf_gpio_pin_clear(PIN_CS);
    spi_write_byte_gyro(0x18 | 0xC0); // OUT_X_L_G with auto-increment

    xl = spi_read_byte_gyro();
    xh = spi_read_byte_gyro();
    yl = spi_read_byte_gyro();
    yh = spi_read_byte_gyro();
    zl = spi_read_byte_gyro();
    zh = spi_read_byte_gyro();

    nrf_gpio_pin_set(PIN_CS);

    *x = (int16_t)((xh << 8) | xl);
    *y = (int16_t)((yh << 8) | yl);
    *z = (int16_t)((zh << 8) | zl);
}

void debug_read_raw_bytes(void) {
    uint8_t raw[6];

    nrf_gpio_pin_clear(PIN_CS);
    spi_write_byte_gyro(0x18 | 0xC0);  // OUT_X_L_G with auto-increment
    for (int i = 0; i < 6; i++) {
        raw[i] = spi_read_byte_gyro();
    }
    nrf_gpio_pin_set(PIN_CS);

    SEGGER_RTT_printf(0, "RAW BYTES: %02X %02X %02X %02X %02X %02X\n",
        raw[0], raw[1], raw[2], raw[3], raw[4], raw[5]);
}
