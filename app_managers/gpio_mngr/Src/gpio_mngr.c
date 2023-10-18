#include "gpio_mngr.h"
#include "string.h"
#include "qspi_mngr.h"

#include "flash_common.h"
#include "adc.h"
#include "main.h"
#include "drs.h"
#include "rtc.h"
#include "device_cfg.h"
#include "mem_helper.h"
#include "network_mngr.h"

#define GPIO_MODULE     "GPIO"

static void gpio_mngr_task(void *arg);
static RV_t flash_set_gpio_settings(gpio_handler_data_t *gpio_settings);
static RV_t flash_get_gpio_settings(gpio_handler_data_t *gpio_settings);
static void init_gpio_state_after_start(gpio_handler_data_t *gpio_settings);
static RV_t get_msg_from_gpio_queue(gpio_handler_data_t *msg_ptr);
static void gpio_mngr_update_data(gpio_handler_data_t data);
static RV_t get_input_gpio_state(gpio_io_t gpio_pin, GPIO_PinState *PinState);
static RV_t update_output_pin_state(gpio_io_t gpio_pin, GPIO_PinState PinState);
static RV_t set_gpio_data_to_datarecord(gpio_handler_data_t gpio_data);

static gpio_io_port_data_t gpio_port_data[GPIO_IO_MAX_VAL] = GPIO_PORT_DATA_INIT;

static gpio_handler_data_t gpio_hndlr_data[GPIO_IO_MAX_VAL] = GPIO_HNDLR_DATA_INIT;

static uint32_t adc_results_dma[4];
const int adc_channel_count = sizeof (adc_results_dma) / sizeof adc_results_dma[0];
volatile int adcConversionComplete = 0;

// Definitions for gpio_data queue
static osMessageQueueId_t gpio_data_queue_handle;
const osMessageQueueAttr_t gpio_data_queue_handle_attributes = {
  .name = "gpio_data_queue"
};

// Definitions for gpio task
osThreadId_t gpio_task_handle;
/* Definitions for Task */
const osThreadAttr_t gpio_task_attributes = {
  .name = "gpio_task",
  .stack_size = GPIO_MNGR_TASK_SIZE,
  .priority = osPriorityNormal,
};

osMessageQueueId_t get_gpio_data_queue_hndlr(void)
{
  return gpio_data_queue_handle;
}

ADC_HandleTypeDef hadc1;

static RV_t flash_set_gpio_settings(gpio_handler_data_t *gpio_settings)
{
  RV_t status = RV_FAILURE;
  qspi_data_t data = {0};
  gpio_handler_data_t temp_gpio_hndlr_data[GPIO_IO_MAX_VAL] = GPIO_HNDLR_DATA_INIT;

  sdrammemcpy(temp_gpio_hndlr_data, gpio_settings, sizeof(gpio_handler_data_t) * GPIO_IO_MAX_VAL);

  for (size_t i = 0; i < GPIO_IO_MAX_VAL; i++)
  {
    temp_gpio_hndlr_data[i].input_start_time = 0;
  }
  
  uint16_t size = 0;
  
  data.len = sizeof(gpio_handler_data_t) * GPIO_IO_MAX_VAL;
  data.data = (uint8_t*)temp_gpio_hndlr_data;
  data.address = FLASH_ADDR_GPIO_STATUS;
  status = qspi_mngr_set_data(&data);

  return status;
}

static RV_t flash_get_gpio_settings(gpio_handler_data_t *gpio_settings)
{
  RV_t status = RV_FAILURE;

  uint16_t size = 0;

  status = qspi_mngr_get_data((uint8_t*)gpio_settings, FLASH_ADDR_GPIO_STATUS, (sizeof(gpio_handler_data_t) * GPIO_IO_MAX_VAL));

  return status;
}

RV_t init_gpio_mngr_setting_from_flash(void)
{
  RV_t status = RV_FAILURE;

  gpio_handler_data_t temp_gpio_hndlr_data[GPIO_IO_MAX_VAL] = GPIO_HNDLR_DATA_INIT;
  status = flash_get_gpio_settings(temp_gpio_hndlr_data);

  do
  {
    if (RV_SUCCESS != status)
    {
      break; 
    }

    for (size_t i = GPIO_OUT_0; i <= GPIO_OUT_3; i++)
    {
      status = gpio_hndlr_data_output_validator(temp_gpio_hndlr_data[i]);
      if (RV_SUCCESS != status)
      {
        break;
      }
      else
      {
        status = RV_SUCCESS;
      }
    }

    if (RV_SUCCESS != status)
    {
      break;
    }
    
    for (size_t i = GPIO_IN_0; i <= GPIO_IN_3; i++)
    {
      status = gpio_hndlr_data_input_validator(temp_gpio_hndlr_data[i]);
      if (RV_SUCCESS != status)
      {
        break;
      }
      else
      {
        status = RV_SUCCESS;
      }
    }

    if (RV_SUCCESS != status)
    {
      break;
    }

    for (size_t i = GPIO_ADC_0; i <= GPIO_ADC_3; i++)
    {
      status = gpio_hndlr_data_adc_validator(temp_gpio_hndlr_data[i]);
      if (RV_SUCCESS != status)
      {
        break;
      }
      else
      {
        status = RV_SUCCESS;
      }
    }

    if (RV_SUCCESS != status)
    {
      break;
    }

    sdrammemcpy(gpio_hndlr_data, temp_gpio_hndlr_data, sizeof(gpio_handler_data_t) * GPIO_IO_MAX_VAL);

    for (size_t i = 0; i < GPIO_IO_MAX_VAL; i++)
    {
      gpio_hndlr_data[i].input_start_time = 0;
    }

  } while (0);
  
  return status;
}

static void init_gpio_state_after_start(gpio_handler_data_t *gpio_settings)
{ 
  for (size_t i = GPIO_OUT_0; i <= GPIO_OUT_3; i++)
  {
    update_output_pin_state(gpio_settings[i].io_pin, gpio_settings[i].PinState);
  }
}

static RV_t get_msg_from_gpio_queue(gpio_handler_data_t *msg_ptr)
{
    assert_param(msg_ptr);

    RV_t status = osMessageQueueGet(gpio_data_queue_handle, msg_ptr, 0, 0);
    
    return status;
}

static void gpio_mngr_update_data(gpio_handler_data_t data)
{
  sdrammemcpy(&gpio_hndlr_data[data.io_pin], &data, sizeof(gpio_handler_data_t));
  gpio_hndlr_data[data.io_pin].input_start_time = 0;
}

RV_t gpio_mngr_init(void)
{
  RV_t status = RV_FAILURE;
  static bool is_init = false;
  do
  {
    if (is_init)
    {
      break;
    }
    is_init = true;


    HAL_ADC_Start(&hadc1);
    HAL_ADC_Start_DMA(&hadc1, adc_results_dma, adc_channel_count);
    
    gpio_mngr_led_init();

    gpio_data_queue_handle = osMessageQueueNew(GPIO_MNGR_QUEUE_LEN, sizeof(gpio_handler_data_t), &gpio_data_queue_handle_attributes);
    if (NULL == gpio_data_queue_handle)
    {
        break;
    } 

    gpio_task_handle = osThreadNew(gpio_mngr_task, NULL, &gpio_task_attributes);
    if (NULL == gpio_task_handle)
    {
        break;
    }

#if GPIO_MNGR_LOG_ENABLE
    DBG_LOG(GPIO_MODULE, "GPIO manager inited");
#endif

    status = RV_SUCCESS;
  } while (0);

 return status; 
}

RV_t gpio_mngr_deinit(void)
{
  RV_t status = RV_FAILURE;
  static bool is_deinit = false;
  do
  {
    if (is_deinit)
    {
      break;
    }
    is_deinit = true;
    vTaskDelete(gpio_task_handle);
    vQueueDelete(gpio_data_queue_handle);
#if GPIO_MNGR_LOG_ENABLE
    DBG_LOG(GPIO_MODULE, "GPIO manager deinited");
#endif
    status = RV_SUCCESS;

  } while (0);

 return status; 
}

RV_t gpio_hndlr_data_input_validator(gpio_handler_data_t gpio_data)
{
  RV_t status = RV_FAILURE;

  do
  {
    if ((gpio_data.gpio_bhwr != GPIO_BHWR_BY_TIME) &&
        (gpio_data.gpio_bhwr != GPIO_BHWR_BY_CHANGE) &&
        (gpio_data.gpio_bhwr != GPIO_BHWR_DISABLED))
    {
      break;
    }
    
    if ((gpio_data.io_pin < GPIO_IN_0) || (gpio_data.io_pin > GPIO_IN_3))
    {
      break;
    }
    
    if (gpio_data.pin_type != GPIO_PIN_WORK_AS_INPUT)
    {
      break;
    }

    if ((gpio_data.timeout > GPIO_MNGR_MAX_GPIO_TIMEOUT_MS)
       || (gpio_data.timeout < GPIO_MNGR_MIN_GPIO_TIMEOUT_MS))
    {
      break;
    }

    if (gpio_data.timeout % GPIO_MNGR_MIN_GPIO_TIMEOUT_MS)
    {
      break;
    }
    
    status = RV_SUCCESS;  
  } while (0);

  return status;
}

RV_t gpio_hndlr_data_output_validator(gpio_handler_data_t gpio_data)
{
  RV_t status = RV_FAILURE;

  do
  {
    if ((gpio_data.gpio_bhwr != GPIO_BHWR_BY_TIME) && (gpio_data.gpio_bhwr != GPIO_BHWR_PERMANENT))
    {
      break;
    }
    
    if ((gpio_data.io_pin < GPIO_OUT_0) || (gpio_data.io_pin > GPIO_OUT_3))
    {
      break;
    }
    
    if (gpio_data.pin_type != GPIO_PIN_WORK_AS_OUTPUT)
    {
      break;
    }
    
    if (gpio_data.PinState > GPIO_PIN_SET)
    {
      break;
    }

    if ((gpio_data.timeout > GPIO_MNGR_MAX_GPIO_TIMEOUT_MS)
       || (gpio_data.timeout < GPIO_MNGR_MIN_GPIO_TIMEOUT_MS))
    {
      break;
    }

    if (gpio_data.timeout % GPIO_MNGR_MIN_GPIO_TIMEOUT_MS)
    {
      break;
    }
    
    
    status = RV_SUCCESS;  
  } while (0);

  return status;
}

RV_t gpio_hndlr_data_adc_validator(gpio_handler_data_t gpio_data)
{
  RV_t status = RV_FAILURE;

  do
  {
    if ((gpio_data.gpio_bhwr != GPIO_BHWR_BY_TIME) &&
        (gpio_data.gpio_bhwr != GPIO_BHWR_DISABLED))
    {
      break;
    }
    
    if ((gpio_data.io_pin < GPIO_ADC_0) || (gpio_data.io_pin > GPIO_ADC_3))
    {
      break;
    }
    
    if (gpio_data.pin_type != GPIO_PIN_WORK_AS_ADC)
    {
      break;
    }
       
    if ((gpio_data.timeout < GPIO_MNGR_MIN_ADC_TIMEOUT_MS) 
        && (gpio_data.gpio_bhwr != GPIO_BHWR_DISABLED))
    {
      break;
    }

    if ((gpio_data.timeout < GPIO_MNGR_MIN_ADC_TIMEOUT_MS) 
        && (gpio_data.gpio_bhwr != GPIO_BHWR_DISABLED))
    {
      break;
    }

    if (gpio_data.timeout > GPIO_MNGR_MAX_ADC_TIMEOUT_MS)
    {
      break;
    }
    
    
    status = RV_SUCCESS;  
  } while (0);

  return status;
}

RV_t set_data_to_gpio_queue(gpio_handler_data_t gpio_data)
{
  RV_t status = RV_FAILURE;

  status = set_msg_to_queue(get_gpio_data_queue_hndlr(), &gpio_data, GPIO_DATA_QUEUE_MSG_PRIOR, GPIO_DATA_QUEUE_MSG_TIMEOUT);
  return status;
}

void HAL_ADC_ConvCpltCallback (ADC_HandleTypeDef *hadc)
{
  HAL_ADC_Stop(&hadc1);
  HAL_ADC_Stop_DMA(&hadc1);
}

void gpio_mngr_pin_get_state(gpio_io_t gpio_pin, GPIO_PinState *pin_state)
{
  *pin_state = gpio_hndlr_data[gpio_pin].PinState;
}

void gpio_mngr_adc_pin_get_val(gpio_io_t gpio_pin, float *adc_v)
{
  *adc_v = gpio_hndlr_data[gpio_pin].adc_val;
}

static RV_t update_output_pin_state(gpio_io_t gpio_pin, GPIO_PinState PinState)
{
  RV_t status = RV_FAILURE;

  switch (gpio_pin)
  {
  case GPIO_OUT_0:
    HAL_GPIO_WritePin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin, PinState);
    status = RV_SUCCESS;
#if GPIO_MNGR_LOG_ENABLE
    DBG_LOG(GPIO_MODULE, "DIG_OUT_%d set state: %d", gpio_pin, PinState);
#endif
    break;

  case GPIO_OUT_1:
    HAL_GPIO_WritePin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin, PinState);
    status = RV_SUCCESS;
#if GPIO_MNGR_LOG_ENABLE
    DBG_LOG(GPIO_MODULE, "DIG_OUT_%d set state: %d", gpio_pin, PinState);
#endif
    break;

  case GPIO_OUT_2:
    HAL_GPIO_WritePin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin, PinState);
    status = RV_SUCCESS;
#if GPIO_MNGR_LOG_ENABLE
    DBG_LOG(GPIO_MODULE, "DIG_OUT_%d set state: %d", gpio_pin, PinState);
#endif
    break;

  case GPIO_OUT_3:
    HAL_GPIO_WritePin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin, PinState);
    status = RV_SUCCESS;
#if GPIO_MNGR_LOG_ENABLE
    DBG_LOG(GPIO_MODULE, "DIG_OUT_%d set state: %d", gpio_pin, PinState);
#endif
    break;

  default:
    break;
  }
  return status;
}

static RV_t get_input_gpio_state(gpio_io_t gpio_pin, GPIO_PinState *PinState)
{
  RV_t status = RV_FAILURE;

  *PinState = HAL_GPIO_ReadPin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin);
  status = RV_SUCCESS;

  return status;
}

static void input_pins_hndlr(void)
{
  GPIO_PinState pin_state = GPIO_PIN_RESET;
  uint64_t timestamp = 0;

  for (size_t i = GPIO_IN_0; i <= GPIO_IN_3; i++)
  {
    switch (gpio_hndlr_data[i].gpio_bhwr)
    {
    case GPIO_BHWR_BY_TIME:
        // timestamp = pdTICKS_TO_MS(xTaskGetTickCount());
        timestamp = RTC_GetEpochTime();        
        if((gpio_hndlr_data[i].input_start_time + (gpio_hndlr_data[i].timeout / 1000)) <= timestamp)
        {
          gpio_hndlr_data[i].input_start_time = timestamp;
          get_input_gpio_state(i, &pin_state);
          gpio_hndlr_data[i].PinState = pin_state;
          set_gpio_data_to_datarecord(gpio_hndlr_data[i]);

#if GPIO_MNGR_LOG_ENABLE
          DBG_VRB(GPIO_MODULE, "Get input pin %d state %d by time", i - (GPIO_OUT_3 + 1), pin_state);
#endif
        }
      break;

    case GPIO_BHWR_BY_CHANGE:
        get_input_gpio_state(i, &pin_state);

        if (gpio_hndlr_data[i].PinState != pin_state)
        {
          gpio_hndlr_data[i].PinState = pin_state;
          set_gpio_data_to_datarecord(gpio_hndlr_data[i]);

#if GPIO_MNGR_LOG_ENABLE
          DBG_VRB(GPIO_MODULE, "Get input pin %d state %d by change", i - (GPIO_OUT_3 + 1), pin_state);
#endif
        }
        
      break;

    case GPIO_BHWR_DISABLED:
      //TODO: add functionality if necessary
      break;

    default:
      break;
    }
  }
} 

static void set_output_pin(gpio_handler_data_t gpio_data)
{
  if (gpio_hndlr_data[gpio_data.io_pin].PinState != gpio_data.PinState)
  {
    update_output_pin_state(gpio_data.io_pin, gpio_data.PinState);
    gpio_mngr_update_data(gpio_data);

    set_gpio_data_to_datarecord(gpio_hndlr_data[gpio_data.io_pin]);

    if (gpio_data.gpio_bhwr != GPIO_BHWR_BY_TIME)
    {
      flash_set_gpio_settings(gpio_hndlr_data);
    }
    else
    {
      // gpio_hndlr_data[gpio_data.io_pin].input_start_time = pdTICKS_TO_MS(xTaskGetTickCount());
      uint64_t timestamp = 0;
      timestamp = RTC_GetEpochTime();
      gpio_hndlr_data[gpio_data.io_pin].input_start_time = timestamp;
    }
    
#if GPIO_MNGR_LOG_ENABLE
    DBG_WRN(GPIO_MODULE, "Set output pin %d state %d", gpio_data.io_pin, gpio_hndlr_data[gpio_data.io_pin].PinState);
#endif
  }
}

static void output_pins_hndlr(void)
{
  GPIO_PinState pin_state = GPIO_PIN_RESET;
  uint64_t timestamp = 0;

  for (size_t i = GPIO_OUT_0; i <= GPIO_OUT_3; i++)
  {
    if (gpio_hndlr_data[i].gpio_bhwr == GPIO_BHWR_BY_TIME)
    {
      // timestamp = pdTICKS_TO_MS(xTaskGetTickCount());
      timestamp = RTC_GetEpochTime();
      if((gpio_hndlr_data[i].input_start_time + (gpio_hndlr_data[i].timeout / 1000)) <= timestamp)
      {
        gpio_hndlr_data[i].input_start_time = timestamp;

        if (gpio_hndlr_data[i].PinState == GPIO_PIN_SET)
        {
          gpio_hndlr_data[i].PinState = GPIO_PIN_RESET;
        }
        else if (gpio_hndlr_data[i].PinState == GPIO_PIN_RESET)
        {
          gpio_hndlr_data[i].PinState = GPIO_PIN_SET;
        }
        
        gpio_hndlr_data[i].gpio_bhwr = GPIO_BHWR_PERMANENT;
        update_output_pin_state(i, gpio_hndlr_data[i].PinState);
        gpio_mngr_update_data(gpio_hndlr_data[i]);
        set_gpio_data_to_datarecord(gpio_hndlr_data[i]);

#if GPIO_MNGR_LOG_ENABLE
        DBG_WRN(GPIO_MODULE, "Set output pin %d state %d by time", i, gpio_hndlr_data[i].PinState);
#endif
      }
    }
  }
} 

static void gpio_queue_data_hndlr(void)
{
  gpio_handler_data_t gpio_data;
  RV_t status = RV_FAILURE;
  
  if (osMessageQueueGetCount(get_gpio_data_queue_hndlr()))
  {
    status = get_msg_from_gpio_queue(&gpio_data);
    if (RV_SUCCESS == status)
    {     
      switch (gpio_data.pin_type)
      {
      case GPIO_PIN_WORK_AS_INPUT:
          gpio_mngr_update_data(gpio_data);
          flash_set_gpio_settings(gpio_hndlr_data);
        break;
      case GPIO_PIN_WORK_AS_OUTPUT:
          set_output_pin(gpio_data);
        break;
      case GPIO_PIN_WORK_AS_ADC:
          gpio_mngr_update_data(gpio_data);
          flash_set_gpio_settings(gpio_hndlr_data);
        break;
      default:
        break;
      }
    }
  }
}

static void get_val_from_adc(gpio_io_t adc_ch, float *adc_val)
{
  float input_voltage = 0;
  uint32_t adc_v = 0;

  switch (adc_ch)
  {
  case GPIO_ADC_0:
    adc_v = adc_results_dma[0];
    break;

  case GPIO_ADC_1:
    adc_v = adc_results_dma[1];
    break;
    
  case GPIO_ADC_2:
    adc_v = adc_results_dma[2];
    break;

  case GPIO_ADC_3:
    adc_v = adc_results_dma[3];
    break;  

  default:
    break;
  }
  
  input_voltage = (float)((adc_v / (float)GPIO_MNGR_ADC_12B_MAX_VAL) * GPIO_MNGR_ADC_REF_VOLTAGE);
  float r_koef = (float)(GPIO_MNGR_ADC_RES_LOW / (GPIO_MNGR_ADC_RES_LOW + GPIO_MNGR_ADC_RES_HIGHT));
  *adc_val =  (float)(input_voltage / r_koef);

}

static void adc_pins_hndlr(void)
{
  float adc_v = 0;
  uint64_t timestamp = 0;
  
  HAL_ADC_Start(&hadc1);
  HAL_ADC_Start_DMA(&hadc1, adc_results_dma, adc_channel_count);

  for (size_t i = GPIO_ADC_0; i <= GPIO_ADC_3; i++)
  {
    switch (gpio_hndlr_data[i].gpio_bhwr)
    {
    case GPIO_BHWR_BY_TIME:
        // timestamp = pdTICKS_TO_MS(xTaskGetTickCount());
        timestamp = RTC_GetEpochTime();
        if((gpio_hndlr_data[i].input_start_time + (gpio_hndlr_data[i].timeout / 1000)) <= timestamp)
        {
          gpio_hndlr_data[i].input_start_time = timestamp;
          get_val_from_adc(i, &adc_v);
          gpio_hndlr_data[i].adc_val = adc_v;
          set_gpio_data_to_datarecord(gpio_hndlr_data[i]);
          
#if GPIO_MNGR_LOG_ENABLE
            DBG_VRB(GPIO_MODULE, "Get ADC pin %d state %.2f by time, timestamp %d", i - (GPIO_IN_3 + 1), adc_v, timestamp);
#endif
        }
      break;

    case GPIO_BHWR_BY_CHANGE:
      // TODO: add functionality if necessary
      break;

    case GPIO_BHWR_DISABLED:
      // TODO: add functionality if necessary
      break;

    default:
      break;
    }
  }

  
} 

static RV_t set_gpio_data_to_datarecord(gpio_handler_data_t gpio_data)
{
  RV_t status = RV_FAILURE;
  data_record_t datarecord = {0};

  datarecord.timestamp = RTC_GetEpochTime();
  datarecord.payload.gpio.gpio_bhwr = gpio_data.gpio_bhwr;
  datarecord.payload.gpio.pin_type = gpio_data.pin_type;
  datarecord.payload.gpio.timeout = gpio_data.timeout;

  switch (gpio_data.pin_type)
  {
  case GPIO_PIN_WORK_AS_OUTPUT:
  datarecord.record_type = DATA_REC_RD_TYPE_GPIO;
      datarecord.payload.gpio.io_pin = gpio_data.io_pin;
      datarecord.payload.gpio.PinState = gpio_data.PinState;
    break;

  case GPIO_PIN_WORK_AS_INPUT:
    datarecord.record_type = DATA_REC_RD_TYPE_GPIO;
    datarecord.payload.gpio.io_pin = gpio_data.io_pin - (GPIO_OUT_3 + 1);
    datarecord.payload.gpio.PinState = gpio_data.PinState;
    break;

  case GPIO_PIN_WORK_AS_ADC:
    datarecord.record_type = DATA_REC_RD_TYPE_ADC;
    datarecord.payload.gpio.io_pin = gpio_data.io_pin - (GPIO_IN_3 + 1);
    datarecord.payload.gpio.adc_val = gpio_data.adc_val;
    break;  

  default:
    break;
  }

  status = set_msg_to_queue(get_data_record_queue_hndlr(), &datarecord, GPIO_DATA_QUEUE_MSG_PRIOR, GPIO_DATA_QUEUE_MSG_TIMEOUT);

  return status;
}

static void indicate_internet_state(void)
{
  bool internet_state = false;
  internet_state = get_ping_state();

  if (false == internet_state)
  {
    gpio_mngr_led_set_state(TM_INTERNET_STATE_LED_NUM, LED_STATE_ON);
  }
  else
  {
    gpio_mngr_led_set_state(TM_INTERNET_STATE_LED_NUM, LED_STATE_OFF);
  }
  
}

static void gpio_mngr_task(void *arg)
{
  // Test settings initialization
  //flash_set_gpio_settings(gpio_hndlr_data);

  init_gpio_state_after_start(gpio_hndlr_data);

  osDelay(1000);

  for (;;)
  {
    gpio_queue_data_hndlr();
    input_pins_hndlr();
    output_pins_hndlr();
    adc_pins_hndlr();
    indicate_internet_state();

    osDelay(GPIO_MNGR_TASK_DELAY);
  }
}


RV_t gpio_mngr_get_gpio_settings(gpio_handler_data_t *gpio_data)
{
  RV_t status = RV_FAILURE;

  sdrammemcpy(gpio_data, &gpio_hndlr_data[gpio_data->io_pin], sizeof(gpio_handler_data_t));
  status = RV_SUCCESS;

  return status;
}

uint8_t gpio_mngr_get_io_idx(gpio_io_t io, gpio_work_t type)
{
    assert_param(io < GPIO_IO_MAX_VAL);
    assert_param(type < GPIO_PIN_WORK_MAX_VAL);

    uint8_t offset = 0;

    switch (type)
    {
        case GPIO_PIN_WORK_AS_OUTPUT:
        offset = 0;
        break;

        case GPIO_PIN_WORK_AS_INPUT:
        offset = 4;
        break;

        case GPIO_PIN_WORK_AS_ADC:
        offset = 8;
        break;

        default:
        return 0;
    }

    return (io - offset);
}

void gpio_mngr_led_init()
{
  HAL_GPIO_WritePin(LED0_GPIO_Port, LED0_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
}

void gpio_mngr_led_set_state(uint8_t led_num, led_state_t led_state)
{
  switch (led_num)
  {
  case 0:
    HAL_GPIO_WritePin(LED0_GPIO_Port, LED0_Pin, led_state);
    break;

  case 1:
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, led_state);
    break;

  case 2:
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, led_state);
    break;  

  default:
    break;
  }
}
