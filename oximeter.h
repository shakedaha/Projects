#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "SEGGER_RTT.h"
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include "nrf_nvmc.h"

// Pins
#define SDA_PIN 31
#define SCL_PIN 15
#define MAX30102_ADDR 0x57
#define SAMPLE_COUNT 100
#define SMOOTH_WINDOW 5
#define SAMPLE_TIMING 30
#define LED1_PIN NRF_GPIO_PIN_MAP(0, 9)   // P0.09
#define LED2_PIN NRF_GPIO_PIN_MAP(0, 10)  // P0.10



void disable_nfc_pins(void);
static void i2c_delay(void);
void SDA_high(void);
void SDA_low(void);
void SCL_high(void);
void SCL_low(void);
uint8_t SDA_read(void);
void i2c_start(void);
void i2c_stop(void);
bool i2c_write_byte(uint8_t byte);
uint8_t i2c_read_byte(bool ack);
void max30102_write_reg(uint8_t reg, uint8_t value);
uint8_t max30102_read_reg(uint8_t reg);
void max30102_read_fifo(uint8_t *buffer);
void max30102_init(void);
void manual_i2c_init(void);
float compute_dc_average(uint32_t *buffer, int len);
uint32_t moving_average(uint32_t *buffer, int index);
int count_peaks(uint32_t *signal, int size);
int average_bpm(int new_bpm);
int detect_peaks_smart(uint32_t *signal, int size, uint32_t baseline, int min_dist);
bool is_signal_valid(uint32_t* buffer, int len, uint32_t threshold);