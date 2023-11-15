/**
  ******************************************************************************
  * @file    gpio_mngr.h
  * @brief   This file contains all the function prototypes for
  *          the gpio_mngr.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __GPIO_MNGR_H__
#define __GPIO_MNGR_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <stdint.h>
#include "device_cfg.h"
#include "common_types.h"
#include "cmsis_os.h"
#include "queue.h"
#include "rtc.h"
#include "logs.h"
#include "gpio.h"

#define GPIO_MNGR_ADC_12B_MAX_VAL       0b111111111111
#define GPIO_MNGR_ADC_REF_VOLTAGE       3.3
#define GPIO_MNGR_ADC_RES_HIGHT         47000.0 // value in Ohm  
#define GPIO_MNGR_ADC_RES_LOW           10000.0 // value in Ohm

#define GPIO_MNGR_TASK_SIZE             1024 * 7
#define GPIO_MNGR_QUEUE_LEN             30
#define GPIO_MNGR_TASK_DELAY            100
#define GPIO_DATA_QUEUE_MSG_PRIOR       0
#define GPIO_DATA_QUEUE_MSG_TIMEOUT     100
#define GPIO_MNGR_MIN_ADC_TIMEOUT_MS    1000
#define GPIO_MNGR_MAX_ADC_TIMEOUT_MS    300000

#define GPIO_MNGR_MAX_GPIO_TIMEOUT_MS   300000 // 5 min
#define GPIO_MNGR_MIN_GPIO_TIMEOUT_MS   1000 // 1 sec


#define GPIO_DATA_INIT(io, port, pin, adc_ch) {	  \
  .io_pin = io,                                   \
  .GPIO_PORT = port,                              \
  .GPIO_Pin = pin,                                \
  .adc_channel = adc_ch,                          \
}                                                 \

#define GPIO_PORT_DATA_INIT {                                                       \
  GPIO_DATA_INIT(GPIO_OUT_0, DIGITAL_OUTPUT_0_GPIO_Port, DIGITAL_OUTPUT_0_Pin, 0),  \
  GPIO_DATA_INIT(GPIO_OUT_1, DIGITAL_OUTPUT_1_GPIO_Port, DIGITAL_OUTPUT_1_Pin, 0),  \
  GPIO_DATA_INIT(GPIO_OUT_2, DIGITAL_OUTPUT_2_GPIO_Port, DIGITAL_OUTPUT_2_Pin, 0),  \
  GPIO_DATA_INIT(GPIO_OUT_3, DIGITAL_OUTPUT_3_GPIO_Port, DIGITAL_OUTPUT_3_Pin, 0),  \
  GPIO_DATA_INIT(GPIO_IN_0, DIGITAL_INPUT_0_GPIO_Port, DIGITAL_INPUT_0_Pin, 0),     \
  GPIO_DATA_INIT(GPIO_IN_1, DIGITAL_INPUT_1_GPIO_Port, DIGITAL_INPUT_1_Pin, 0),     \
  GPIO_DATA_INIT(GPIO_IN_2, DIGITAL_INPUT_2_GPIO_Port, DIGITAL_INPUT_2_Pin, 0),     \
  GPIO_DATA_INIT(GPIO_IN_3, DIGITAL_INPUT_3_GPIO_Port, DIGITAL_INPUT_3_Pin, 0),     \
  GPIO_DATA_INIT(GPIO_ADC_0, 0, 0, 4),     \
  GPIO_DATA_INIT(GPIO_ADC_1, 0, 0, 5),     \
  GPIO_DATA_INIT(GPIO_ADC_2, 0, 0, 6),     \
  GPIO_DATA_INIT(GPIO_ADC_3, 0, 0, 7),     \
}                                                                                   \

#define GPIO_HNDLR_INIT(io, pn_tp, pn_st, gp_bhwr, tm_out, start_time, adc_v) {	\
  .io_pin = io,                                                                 \
  .pin_type = pn_tp,                                                            \
  .PinState = pn_st,                                                            \
  .gpio_bhwr = gp_bhwr,                                                         \
  .timeout = tm_out,                                                            \
  .input_start_time = start_time,                                               \
  .adc_val = adc_v,                                                             \
}                                                                               \

#define GPIO_HNDLR_DATA_INIT {                                                                   \
  GPIO_HNDLR_INIT(GPIO_OUT_0, GPIO_PIN_WORK_AS_OUTPUT,  0, GPIO_BHWR_PERMANENT, 0,    0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_OUT_1, GPIO_PIN_WORK_AS_OUTPUT,  0, GPIO_BHWR_PERMANENT, 0,    0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_OUT_2, GPIO_PIN_WORK_AS_OUTPUT,  0, GPIO_BHWR_PERMANENT, 0,    0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_OUT_3, GPIO_PIN_WORK_AS_OUTPUT,  0, GPIO_BHWR_PERMANENT, 0,    0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_IN_0,  GPIO_PIN_WORK_AS_INPUT,   0, GPIO_BHWR_DISABLED, 0,    0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_IN_1,  GPIO_PIN_WORK_AS_INPUT,   0, GPIO_BHWR_DISABLED, 0,    0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_IN_2,  GPIO_PIN_WORK_AS_INPUT,   0, GPIO_BHWR_DISABLED, 0,    0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_IN_3,  GPIO_PIN_WORK_AS_INPUT,   0, GPIO_BHWR_DISABLED, 0,    0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_ADC_0, GPIO_PIN_WORK_AS_ADC,     0, GPIO_BHWR_DISABLED,   GPIO_MNGR_MIN_ADC_TIMEOUT_MS, 0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_ADC_1, GPIO_PIN_WORK_AS_ADC,     0, GPIO_BHWR_DISABLED,   GPIO_MNGR_MIN_ADC_TIMEOUT_MS, 0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_ADC_2, GPIO_PIN_WORK_AS_ADC,     0, GPIO_BHWR_DISABLED,   GPIO_MNGR_MIN_ADC_TIMEOUT_MS, 0, 0.0),  \
  GPIO_HNDLR_INIT(GPIO_ADC_3, GPIO_PIN_WORK_AS_ADC,     0, GPIO_BHWR_DISABLED,   GPIO_MNGR_MIN_ADC_TIMEOUT_MS, 0, 0.0),  \
}                                                                                               \

typedef enum
{
  GPIO_OUT_0,
  GPIO_OUT_1,
  GPIO_OUT_2,
  GPIO_OUT_3,
  GPIO_IN_0,
  GPIO_IN_1,
  GPIO_IN_2,
  GPIO_IN_3,
  GPIO_ADC_0,
  GPIO_ADC_1,
  GPIO_ADC_2,
  GPIO_ADC_3,
  GPIO_IO_MAX_VAL,
}gpio_io_t;

typedef enum
{
  GPIO_PIN_WORK_AS_OUTPUT,
  GPIO_PIN_WORK_AS_INPUT,
  GPIO_PIN_WORK_AS_ADC,
  GPIO_PIN_WORK_MAX_VAL,
}gpio_work_t;

typedef enum
{
  GPIO_BHWR_DISABLED,
  GPIO_BHWR_BY_TIME,
  GPIO_BHWR_BY_CHANGE,
  GPIO_BHWR_PERMANENT,
  GPIO_BHWR_MAX_VAL,
}gpio_behavior_t;

typedef struct 
{
  gpio_io_t io_pin;
  GPIO_TypeDef* GPIO_PORT; 
  uint16_t GPIO_Pin;
  uint16_t adc_channel; 
}gpio_io_port_data_t;


typedef struct
{
  gpio_work_t     pin_type;
  gpio_io_t       io_pin;
  GPIO_PinState   PinState;
  gpio_behavior_t gpio_bhwr;
  uint32_t        timeout;
  uint64_t        input_start_time;
  float           adc_val;
} gpio_handler_data_t;

typedef struct
{
  gpio_handler_data_t gpio_handler_data[GPIO_IO_MAX_VAL];
  uint32_t            magic_number;
} gpio_nvm_data_t;

typedef struct
{
  gpio_io_t       io_pin;
  gpio_work_t     pin_type;
  GPIO_PinState   PinState;
  gpio_behavior_t gpio_bhwr;
  float           adc_val;
  uint32_t        timeout;
}gpio_data_t;

typedef enum
{
  LED_STATE_ON = 0,
  LED_STATE_OFF
}led_state_t;

void gpio_mngr_pin_get_state(gpio_io_t gpio_pin, GPIO_PinState *pin_state);
void gpio_mngr_adc_pin_get_val(gpio_io_t gpio_pin, float *adc_v);

void gpio_mngr_output_pin_get_state(gpio_io_t gpio_pin, GPIO_PinState *pin_state);

RV_t gpio_hndlr_data_input_validator(gpio_handler_data_t gpio_data);
RV_t gpio_hndlr_data_output_validator(gpio_handler_data_t gpio_data);
RV_t gpio_hndlr_data_adc_validator(gpio_handler_data_t gpio_data);

osMessageQueueId_t get_gpio_data_queue_hndlr(void);
RV_t set_data_to_gpio_queue(gpio_handler_data_t gpio_data);

RV_t init_gpio_mngr_setting_from_flash(void);

RV_t gpio_mngr_get_gpio_settings(gpio_handler_data_t *gpio_data);
RV_t gpio_mngr_init(void);
RV_t gpio_mngr_deinit(void);

uint8_t gpio_mngr_get_io_idx(gpio_io_t io, gpio_work_t type);
void gpio_mngr_led_init();
void gpio_mngr_led_set_state(uint8_t led_num, led_state_t led_state);

#ifdef __cplusplus
}
#endif

#endif /* __GPIO_MNGR_H__ */
