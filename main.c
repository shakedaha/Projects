__attribute__((used)) void TIMER2_IRQHandler(void);

#include <stdint.h>
#include "nrf_gpio.h"
#include "nrf_delay.h"
#include "nrf_timer.h"
#include "nrf_ppi.h"
#include "nrf_gpiote.h"
#include "SEGGER_RTT.h"
#include "nrf.h"
#include "nrf52840.h"
#include "nrf_saadc.h"
#include "gyro.h"
#include "oximeter.h"
#include "temp_sensor.h"
#include "leds.h"
#include "Bluetooth.h"

static uint32_t red_buffer[SAMPLE_COUNT];
static uint32_t ir_buffer[SAMPLE_COUNT];
static uint8_t hello[] = { 'H', 'E', 'L', 'L', 'O' , '\n'};
static uint8_t rx_buffer[3]; 
static int menuflag;

/*
typedef enum {
    STATE_IDLE,
    STATE_MEASURING,
    STATE_DONE
} pulse_state_t;

volatile pulse_state_t pulse_state = STATE_IDLE;
volatile uint32_t seconds_counter = 0;
volatile uint32_t pulse_sample_index = 0;
volatile bool oximeter_trigger_sample = false;


#define PULSE_SAMPLE_MAX 60   // 60 samples = 1 per second for 1 min

uint32_t ir_samples[PULSE_SAMPLE_MAX];
uint32_t red_samples[PULSE_SAMPLE_MAX];


void timer2_init(void)
{
    NRF_TIMER2->MODE = TIMER_MODE_MODE_Timer;
    NRF_TIMER2->PRESCALER = 4; // 1 MHz tick
    NRF_TIMER2->BITMODE = TIMER_BITMODE_BITMODE_16Bit;
    NRF_TIMER2->CC[0] = 1000000; // 1Hz = 1M ticks
    NRF_TIMER2->SHORTS = TIMER_SHORTS_COMPARE0_CLEAR_Enabled;
    NRF_TIMER2->INTENSET = TIMER_INTENSET_COMPARE0_Enabled << TIMER_INTENSET_COMPARE0_Pos;

    NVIC_ClearPendingIRQ(TIMER2_IRQn);
    NVIC_EnableIRQ(TIMER2_IRQn);%

    NRF_TIMER2->TASKS_START = 1;
}

void TIMER2_IRQHandler(void)
{
    if (NRF_TIMER2->EVENTS_COMPARE[0]) {
        NRF_TIMER2->EVENTS_COMPARE[0] = 0;

        seconds_counter++;

        if (pulse_state == STATE_IDLE && seconds_counter % 30 == 0) {
            pulse_state = STATE_MEASURING;%
            pulse_sample_index = 0;
        }

        if (pulse_state == STATE_MEASURING && pulse_sample_index < PULSE_SAMPLE_MAX) {
            oximeter_trigger_sample = true;
        }
    }
}

*/
int main(void)
{
  int count = 0;
  //for Gyro
  static int steps_cnt = 0,prevstep = 0,stepflag = 0;
  static int step_state = 0;
  int x, y, z;
  float x_dps, y_dps, z_dps;
  uint8_t who_am_i = 0;
  uint8_t xl, xh, yl, yh, zl, zh;
  uint8_t gyro_status, fifo_ctrl, int_gen_src_g;

  //for Oximeter
  static int spoval;
  int bpm;
  int sample_index = 0;
  uint8_t data[6];
  float ir_dc, red_dc, ir_ac, red_ac;
  float ratio, spo2 = 0.0;
  uint32_t ir_min = UINT32_MAX, ir_max = 0;
  uint32_t red_min = UINT32_MAX, red_max = 0;
  uint32_t ir_sum = 0, red_sum = 0;
  static int measure_flag = 0;

  //for Temp sensor
  int temp = 0;
  int16_t adc_value = 0;
  int temp_avg = 0;
  int16_t adc_avg = 0;
  static int temp_flag = 0;
  
  //for Bluetooth
  char msg[64];
  int len; 
  
  // General initialization
  SEGGER_RTT_Init();
  disable_nfc_pins();
  leds_init();
  //timer2_init();

  //Gyro initialization
  spi_init_gyro();
  disable_mag_block();

  nrf_gpio_pin_clear(PIN_CS);
  spi_write_byte_gyro(0x8F);  // WHO_AM_I register
  who_am_i = spi_read_byte_gyro();
  nrf_gpio_pin_set(PIN_CS);

  SEGGER_RTT_printf(0, "WHO_AM_I = 0x%02X\n", who_am_i);
  nrf_delay_ms(500);
    
  lsm9ds1_write_reg(0x22, 0x00);  // Clear reset bits
  nrf_delay_ms(10);
  lsm9ds1_write_reg(0x22, 0x04);  // Enable auto-increment
  lsm9ds1_write_reg(0x10, 0x60);  // ODR = 119Hz, Enable X/Y/Z
  lsm9ds1_write_reg(0x1E, 0x38);  // CTRL_REG4 = 0b00111000 → enable XYZ    
  lsm9ds1_write_reg(0x11, 0x40);  // CTRL_REG2_G: BDU = 1

  //Oximiter initialization
  manual_i2c_init();
  max30102_init();
  //Temp sensor initialization
  saadc_init();
  //Bluetooth init
  uart_gpio_init();
  uart_init();
  
  //uart_send_blocking((const char*)hello, sizeof(hello));
  while(1)
  {
  
    //Gyro Loop
    gyro_status = lsm9ds1_read_reg(0x17);
    fifo_ctrl = lsm9ds1_read_reg(0x2E);
    int_gen_src_g = lsm9ds1_read_reg(0x26);
    xl = lsm9ds1_read_reg(0x18);
    xh = lsm9ds1_read_reg(0x19);
    yl = lsm9ds1_read_reg(0x1A);
    yh = lsm9ds1_read_reg(0x1B);
    zl = lsm9ds1_read_reg(0x1C);
    zh = lsm9ds1_read_reg(0x1D);

    x = (int16_t)((xh << 8) | xl);
    y = (int16_t)((yh << 8) | yl);
    z = (int16_t)((zh << 8) | zl);
    x_dps = x*SENS;
    y_dps = y*SENS;
    z_dps = z*SENS;

    //SEGGER_RTT_printf(0, "OUT_X: 0x%02X%02X (%d), OUT_Y: 0x%02X%02X (%d), OUT_Z: 0x%02X%02X (%d)\n",xh, xl, (int)x_dps, yh, yl, (int)y_dps,zh, zl, (int)z_dps);

    if((((int)x_dps == -1) || ((int)x_dps == 0)) && (((int)y_dps == -1) || ((int)y_dps == 0)) && (((int)z_dps == -1) || ((int)z_dps == 0)))
    {
      //SEGGER_RTT_printf(0, "Now You Static, Take a Rest :) \n");
    }
    else if ((z_dps <= -30) || (z_dps >= 30)){
      //steps_cnt++;
      //SEGGER_RTT_printf(0, "You made %d Steps\n", steps_cnt);
      led_yellow_ant_on();
      nrf_delay_ms(1000);
      led_yellow_ant_off();
      nrf_delay_ms(1000);
    }

       if (step_state == 0) {
      if (z_dps < -30) {
          step_state = -1;  // Detected downward trigger
      } else if (z_dps > 30) {
          step_state = 1;   // Detected upward trigger
      }
      } 
      else if (step_state == -1 && z_dps > 30) {
      steps_cnt++;
      step_state = 0;

      //len = snprintf(msg, sizeof(msg), "Steps: %d\n", steps_cnt);
      //uart_send_blocking(msg, len);
      }
      else if (step_state == 1 && z_dps < -30) {
      steps_cnt++;
      step_state = 0;

      //len = snprintf(msg, sizeof(msg), "Steps: %d\n", steps_cnt);
      //uart_send_blocking(msg, len);
      }

    //if (prevstep != steps_cnt)
    //{
       //len = snprintf(msg, sizeof(msg), "Steps: %d\n",steps_cnt);
       //uart_send_blocking(msg, len);
       //prevstep = steps_cnt;
    //}


          
    //Oximeter Loop
    
    max30102_read_fifo(data);

        uint32_t red = ((uint32_t)(data[0] & 0x03) << 16) | ((uint32_t)data[1] << 8) | data[2];
        uint32_t ir  = ((uint32_t)(data[3] & 0x03) << 16) | ((uint32_t)data[4] << 8) | data[5];

        red_buffer[sample_index] = red;
        ir_buffer[sample_index] = ir;
        sample_index++;
      
        nrf_delay_ms(10);  // 100Hz sampling

        if (sample_index >= SAMPLE_COUNT) {
            uint32_t smoothed_red[SAMPLE_COUNT];
            uint32_t smoothed_ir[SAMPLE_COUNT];
            for (int i = 0; i < SAMPLE_COUNT; i++) {
                smoothed_red[i] = moving_average(red_buffer, i);
                smoothed_ir[i] = moving_average(ir_buffer, i);
            }

            uint32_t ir_min = UINT32_MAX, ir_max = 0;
            uint32_t red_min = UINT32_MAX, red_max = 0;
            uint64_t ir_sum = 0, red_sum = 0;
            for (int i = 0; i < SAMPLE_COUNT; i++) {
                if (smoothed_ir[i] > ir_max) ir_max = smoothed_ir[i];
                if (smoothed_ir[i] < ir_min) ir_min = smoothed_ir[i];
                if (smoothed_red[i] > red_max) red_max = smoothed_red[i];
                if (smoothed_red[i] < red_min) red_min = smoothed_red[i];

                ir_sum += smoothed_ir[i];
                red_sum += smoothed_red[i];
            }

            float ir_dc = ir_sum / (float)SAMPLE_COUNT;
            float red_dc = red_sum / (float)SAMPLE_COUNT;
            float ir_ac = ir_max - ir_min;
            float red_ac = red_max - red_min;

            float ratio = (red_ac * ir_dc) / (ir_ac * red_dc + 1.0f);
            float spo2 = 110.0f - 25.0f * ratio;
            if (spo2 < 70 || spo2 > 100) spo2 = 0;

            int raw_peak_count = detect_peaks_smart(smoothed_ir, SAMPLE_COUNT, ir_dc, 60); // 400ms debounce
            bpm = raw_peak_count * (60 * 1000 / (SAMPLE_COUNT * 10));
            if (bpm < 30 || bpm > 200) bpm = 0;

            bpm = average_bpm(bpm);

            //if (spo2 <= 96) led_on(); else led_off();
            if (is_signal_valid(smoothed_ir, SAMPLE_COUNT, 20000)) {
                spoval = (int)spo2;
                SEGGER_RTT_printf(0, "BPM: %d  |  SpO2: %d %%\n", bpm, (int)spo2);
                //len = snprintf(msg, sizeof(msg), "BPM: %d SPO : %d\n",bpm, (int)spo2);
                //uart_send_blocking(msg, len);
            } 
            else
            {
                SEGGER_RTT_printf(0, "Finger not detected or signal too low.\n");
                bpm = 0;
                spo2 = 0;
            }
            sample_index = 0;
        }

    //Temp Sensor Loop
     temp_flag++;
     adc_avg += read_adc_raw();

     if(temp_flag > 9)
     {
        adc_avg /= 10;
        temp_avg = (int)convert_to_temperature(adc_avg);
       // SEGGER_RTT_printf(0, "ADC: %d \n", adc_avg);
        //SEGGER_RTT_printf(0, "Temp: %d C\n", temp_avg);
        if(temp_avg < 27)
        {
          led_green_ant_on();
        }
        else if (temp_avg >= 27 && temp_avg <= 37)
        {
          led_green_ant_off();
        }
        temp_flag = 0;
     }

      //uart_receive_blocking(rx_buffer, 3);  
      //SEGGER_RTT_printf(0, "%c",rx_buffer[0]);
     // PRINTING MENU 
     if(menuflag == 0)
     {
        //SEGGER_RTT_printf(0, "OUT_X: 0x%02X%02X (%d), OUT_Y: 0x%02X%02X (%d), OUT_Z: 0x%02X%02X (%d)\n",xh, xl, (int)x_dps, yh, yl, (int)y_dps,zh, zl, (int)z_dps);
        //SEGGER_RTT_printf(0, "Now You Static, Take a Rest :) \n");
        //SEGGER_RTT_printf(0, "You made %d Steps\n", steps_cnt);
        // SEGGER_RTT_printf(0, "BPM: %d  |  SpO2: %d %%\n", bpm, (int)spo2);
        // SEGGER_RTT_printf(0, "ADC: %d \n", adc_avg);
        //SEGGER_RTT_printf(0, "Temp: %d C\n", temp_avg);
     }
     if(menuflag == 1)
     {
        //SEGGER_RTT_printf(0, "OUT_X: 0x%02X%02X (%d), OUT_Y: 0x%02X%02X (%d), OUT_Z: 0x%02X%02X (%d)\n",xh, xl, (int)x_dps, yh, yl, (int)y_dps,zh, zl, (int)z_dps);
        //SEGGER_RTT_printf(0, "Now You Static, Take a Rest :) \n");
        //SEGGER_RTT_printf(0, "You made %d Steps\n", steps_cnt);
     }
     if(menuflag == 2)
     {
        // SEGGER_RTT_printf(0, "BPM: %d  |  SpO2: %d %%\n", bpm, (int)spo2);

     }
     if(menuflag == 3)
     {
        // SEGGER_RTT_printf(0, "ADC: %d \n", adc_avg);
        //SEGGER_RTT_printf(0, "Temp: %d C\n", temp_avg);
     }

    if (count >= 100 )
    {
      SEGGER_RTT_printf(0, "%d|%d|%d|%d %%\n",steps_cnt, temp_avg, bpm, spoval);
      len = snprintf(msg, sizeof(msg), "%d|%d|%d|%d|\n",steps_cnt, temp_avg, bpm, spoval);
      uart_send_blocking(msg, len);
      count = 0;
    }
    else
    {
      count ++;
    }
    nrf_delay_ms(50000);      
  }

}
