#include "nrf.h"
#include "nrf_saadc.h"
#include "SEGGER_RTT.h"
#include "nrf_gpio.h"
#include "temp_sensor.h"


void delay(int useconds)
{
   for (volatile int i = 0; i < useconds; i++) {
        // Do nothing, just wait
    }
}


void saadc_init(void)
{
    NRF_P0->PIN_CNF[2] = 0; // Make sure P0.02 is analog

    NRF_SAADC->ENABLE = SAADC_ENABLE_ENABLE_Enabled;
    NRF_SAADC->RESOLUTION = SAADC_RESOLUTION_VAL_12bit;

    NRF_SAADC->CH[0].CONFIG =
        (SAADC_CH_CONFIG_GAIN_Gain1_4 << SAADC_CH_CONFIG_GAIN_Pos) |
        (SAADC_CH_CONFIG_MODE_SE << SAADC_CH_CONFIG_MODE_Pos) |
        (SAADC_CH_CONFIG_REFSEL_Internal << SAADC_CH_CONFIG_REFSEL_Pos) |
        (SAADC_CH_CONFIG_TACQ_10us << SAADC_CH_CONFIG_TACQ_Pos);

    NRF_SAADC->CH[0].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput0; // AIN0 (P0.02)
}

int16_t read_adc_raw(void)
{
    int16_t result = 0;

    NRF_SAADC->RESULT.PTR = (uint32_t)&result;
    NRF_SAADC->RESULT.MAXCNT = 1;

    NRF_SAADC->TASKS_START = 1;
    while (!NRF_SAADC->EVENTS_STARTED);
    NRF_SAADC->EVENTS_STARTED = 0;

    NRF_SAADC->TASKS_SAMPLE = 1;
    while (!NRF_SAADC->EVENTS_END);
    NRF_SAADC->EVENTS_END = 0;

    NRF_SAADC->TASKS_STOP = 1;
    while (!NRF_SAADC->EVENTS_STOPPED);
    NRF_SAADC->EVENTS_STOPPED = 0;

    return result;
}

float convert_to_temperature(int16_t adc_raw)
{
    float voltage = adc_raw * (VDD / 4096.0); // 12-bit ADC
    float temperature_c = (voltage - 0.4) / 0.0195; // MCP9701 conversion

    return temperature_c;
}


/*
int main(void)
{ 
    NRF_P1->DIR |= (1 << 11); // Set P1.11 as output
    SEGGER_RTT_WriteString(0, "RTT Logger Initialized!\n");
    saadc_init();
    int temp = 0;
    int16_t adc_value = 0;
    int temp_avg = 0;
    int16_t adc_avg = 0;
    while (1)
    {
        for(int i = 0; i<=9; i++)
        {
          adc_avg += read_adc_raw(); 
        }
        
        adc_avg /= 10;
        temp_avg = (int)convert_to_temperature(adc_avg);

        SEGGER_RTT_printf(0, "ADC: %d \n", adc_avg);
        SEGGER_RTT_printf(0, "Temp: %d C\n", temp_avg);

        if(temp_avg < 27)
        {
          led_on();
        }
        
        else if (temp_avg >= 27 && temp_avg <= 37)
        {
          led_off();
        }
        delay(1000000);
    }
}
*/