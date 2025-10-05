
//**********************************Oximeter-I2C-05.05.2025 (Stable BPM version)***************************//

#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "SEGGER_RTT.h"
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include "nrf_nvmc.h"

#define SDA_PIN 31
#define SCL_PIN 15
#define MAX30102_ADDR 0x57
#define SAMPLE_COUNT 800
#define SMOOTH_WINDOW 5
#define BPM_AVG_SIZE 5
#define LED1_PIN NRF_GPIO_PIN_MAP(0, 9)
#define LED2_PIN NRF_GPIO_PIN_MAP(0, 10)

static void i2c_delay(void) { nrf_delay_us(5); }
/*
void disable_nfc_pins(void) {
    if ((NRF_UICR->NFCPINS & UICR_NFCPINS_PROTECT_Msk) != UICR_NFCPINS_PROTECT_Disabled << UICR_NFCPINS_PROTECT_Pos) {
        NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen;
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy);
        NRF_UICR->NFCPINS = (UICR_NFCPINS_PROTECT_Disabled << UICR_NFCPINS_PROTECT_Pos);
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy);
        NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren;
        while (NRF_NVMC->READY == NVMC_READY_READY_Busy);
        NVIC_SystemReset();
    }
}

void leds_init(void)
{
    nrf_gpio_cfg_output(LED1_PIN);
    nrf_gpio_cfg_output(LED2_PIN);
}*/

void led_on(void) { nrf_gpio_pin_set(LED2_PIN); }
void led_off(void) { nrf_gpio_pin_clear(LED2_PIN); }

void SDA_high(void) { nrf_gpio_cfg_input(SDA_PIN, NRF_GPIO_PIN_PULLUP); }
void SDA_low(void)  { nrf_gpio_cfg_output(SDA_PIN); nrf_gpio_pin_clear(SDA_PIN); }
void SCL_high(void) { nrf_gpio_cfg_input(SCL_PIN, NRF_GPIO_PIN_PULLUP); }
void SCL_low(void)  { nrf_gpio_cfg_output(SCL_PIN); nrf_gpio_pin_clear(SCL_PIN); }
uint8_t SDA_read(void) { return nrf_gpio_pin_read(SDA_PIN); }

void i2c_start(void) { SDA_high(); SCL_high(); i2c_delay(); SDA_low(); i2c_delay(); SCL_low(); }
void i2c_stop(void) { SDA_low(); SCL_high(); i2c_delay(); SDA_high(); i2c_delay(); }

bool i2c_write_byte(uint8_t byte) {
    for (int i = 0; i < 8; i++) {
        (byte & 0x80) ? SDA_high() : SDA_low();
        i2c_delay(); SCL_high(); i2c_delay(); SCL_low(); i2c_delay();
        byte <<= 1;
    }
    SDA_high(); i2c_delay();
    SCL_high(); i2c_delay();
    bool ack = !SDA_read(); SCL_low(); return ack;
}

uint8_t i2c_read_byte(bool ack) {
    uint8_t byte = 0; SDA_high();
    for (int i = 0; i < 8; i++) {
        byte <<= 1; SCL_high(); i2c_delay();
        if (SDA_read()) byte |= 1;
        SCL_low(); i2c_delay();
    }
    (ack ? SDA_low() : SDA_high()); i2c_delay();
    SCL_high(); i2c_delay(); SCL_low(); SDA_high(); return byte;
}

void max30102_write_reg(uint8_t reg, uint8_t value) {
    i2c_start(); i2c_write_byte((MAX30102_ADDR << 1) | 0);
    i2c_write_byte(reg); i2c_write_byte(value); i2c_stop();
}

uint8_t max30102_read_reg(uint8_t reg) {
    i2c_start(); i2c_write_byte((MAX30102_ADDR << 1) | 0); i2c_write_byte(reg);
    i2c_start(); i2c_write_byte((MAX30102_ADDR << 1) | 1);
    uint8_t value = i2c_read_byte(false); i2c_stop(); return value;
}

void max30102_read_fifo(uint8_t *buffer) {
    i2c_start(); i2c_write_byte((MAX30102_ADDR << 1) | 0);
    i2c_write_byte(0x07); i2c_start(); i2c_write_byte((MAX30102_ADDR << 1) | 1);
    for (int i = 0; i < 6; i++) buffer[i] = i2c_read_byte(i < 5);
    i2c_stop();
}

void max30102_init(void) {
    max30102_write_reg(0x09, 0x40);
    nrf_delay_ms(10);
    max30102_write_reg(0x04, 0); max30102_write_reg(0x05, 0); max30102_write_reg(0x06, 0);
    max30102_write_reg(0x08, 0x4F);
    max30102_write_reg(0x0A, 0x27);
    max30102_write_reg(0x0C, 0x24); max30102_write_reg(0x0D, 0x24);
    max30102_write_reg(0x11, 0x21); max30102_write_reg(0x09, 0x03);
}

void manual_i2c_init(void) {
    nrf_gpio_cfg_output(SDA_PIN); nrf_gpio_cfg_output(SCL_PIN);
    SDA_high(); SCL_high();
}

uint32_t moving_average(uint32_t *buffer, int index) {
    uint32_t sum = 0;
    int count = 0;
    int start = (index - SMOOTH_WINDOW + 1 < 0) ? 0 : index - SMOOTH_WINDOW + 1;

    for (int i = start; i <= index; i++) {
        sum += buffer[i];
        count++;
    }

    return (count > 0) ? (sum / count) : 0;
}


int detect_peaks_smart(uint32_t *signal, int size, uint32_t baseline, int min_dist) {
    int peaks = 0;
    int last_peak = -min_dist;

    float threshold = baseline * 1.02f; // Only 2% above baseline

    for (int i = 1; i < size - 1; i++) {
        bool is_peak = (signal[i] >= signal[i - 1]) && (signal[i] > signal[i + 1]);

        if (is_peak && signal[i] > threshold) {
            if ((i - last_peak) >= min_dist) {
                peaks++;
                last_peak = i;
            }
        }
    }

    return peaks;
}



int bpm_buffer[BPM_AVG_SIZE] = {0};
int bpm_index = 0;

int average_bpm(int new_bpm) {
    bpm_buffer[bpm_index] = new_bpm;
    bpm_index = (bpm_index + 1) % BPM_AVG_SIZE;

    int sum = 0, count = 0;
    for (int i = 0; i < BPM_AVG_SIZE; i++) {
        if (bpm_buffer[i] > 0) {
            sum += bpm_buffer[i];
            count++;
        }
    }
    return (count > 0) ? (sum / count) : 0;
}

bool is_signal_valid(uint32_t* buffer, int len, uint32_t threshold) {
    uint32_t sum = 0;
    for (int i = 0; i < len; i++) sum += buffer[i];
    uint32_t avg = sum / len;
    return avg > threshold;  // e.g., threshold = 20000
}
