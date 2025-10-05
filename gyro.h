#include <stdint.h>
#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "nrf_timer.h"
#include "nrf_ppi.h"
#include "nrf_gpiote.h"
#include "SEGGER_RTT.h"
#include "nrf.h"


#define PIN_SCK   NRF_GPIO_PIN_MAP(1, 7)
#define PIN_MOSI  NRF_GPIO_PIN_MAP(1, 1)
#define PIN_MISO  NRF_GPIO_PIN_MAP(1, 6)
#define PIN_CS    NRF_GPIO_PIN_MAP(1, 4)
#define CS_M_PIN  NRF_GPIO_PIN_MAP(1, 2)

#define SENS 0.00875f

#define SPI_CLK_PERIOD_US 4  // ~125kHz

void delay_timer_cycles(uint32_t us);
void disable_mag_block(void);
void spi_gpio_init_gyro(void);
void spi_sck_pulse_gyro(void);
void spi_write_byte_gyro(uint8_t byte);
uint8_t spi_read_byte_gyro(void);
uint8_t lsm9ds1_read_reg(uint8_t reg);
void lsm9ds1_write_reg(uint8_t reg, uint8_t val);
void lsm9ds1_read_gyro_raw_manual(int16_t* x, int16_t* y, int16_t* z);
void debug_read_raw_bytes(void);
void spi_init_gyro(void);
uint8_t spi_transfer_gyro(uint8_t tx);

