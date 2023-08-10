#include "gpio_mngr.h"
#include "string.h"
#include "qspi_mngr.h"

#include "flash_common.h"

#define GPIO_MODULE     "GPIO"

static void gpio_mngr_task(void *arg);
static RV_t flash_set_gpio_settings(gpio_handler_data_t *gpio_settings);
static RV_t flash_get_gpio_settings(gpio_handler_data_t *gpio_settings);
static void init_gpio_state_after_start(gpio_handler_data_t *gpio_settings);
static RV_t get_msg_from_gpio_queue(gpio_handler_data_t *msg_ptr);
static void gpio_mngr_update_data(gpio_handler_data_t data);
static RV_t get_input_gpio_state(gpio_io_t gpio_pin, GPIO_PinState *PinState);
static RV_t update_output_pin_state(gpio_io_t gpio_pin, GPIO_PinState PinState);

static gpio_io_port_data_t gpio_port_data[GPIO_IO_MAX_VAL] = GPIO_PORT_DATA_INIT;
static gpio_handler_data_t gpio_hndlr_data[GPIO_IO_MAX_VAL] = GPIO_HNDLR_DATA_INIT;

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

static RV_t flash_set_gpio_settings(gpio_handler_data_t *gpio_settings)
{
  RV_t status = RV_FAILURE;
  qspi_data_t data = {0};

  uint16_t size = 0;
  
  data.len = sizeof(gpio_handler_data_t) * GPIO_IO_MAX_VAL;
  data.data = (uint8_t*)gpio_settings;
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

RV_t init_gpio_mngr_setting_fron_flash(void)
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

    memcpy(gpio_hndlr_data, temp_gpio_hndlr_data, sizeof(gpio_handler_data_t) * GPIO_IO_MAX_VAL);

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
  memcpy(&gpio_hndlr_data[data.io_pin], &data, sizeof(gpio_handler_data_t));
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

    #ifdef GPIO_MNGR_LOG_ENABLE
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
    #ifdef GPIO_MNGR_LOG_ENABLE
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
    if ((gpio_data.gpio_bhwr != GPIO_BHWR_BY_TIME) && (gpio_data.gpio_bhwr != GPIO_BHWR_BY_CHANGE))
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

void gpio_mngr_pin_get_state(gpio_io_t gpio_pin, GPIO_PinState *pin_state)
{
  *pin_state = gpio_hndlr_data[gpio_pin].PinState;
}

static RV_t update_output_pin_state(gpio_io_t gpio_pin, GPIO_PinState PinState)
{
  RV_t status = RV_FAILURE;

  switch (gpio_pin)
  {
  case GPIO_OUT_0:
    HAL_GPIO_WritePin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin, PinState);
    status = RV_SUCCESS;
    #ifdef GPIO_MNGR_LOG_ENABLE
      DBG_LOG(GPIO_MODULE, "DIG_OUT_%d set state: %d", gpio_pin, PinState);
    #endif
    break;

  case GPIO_OUT_1:
    HAL_GPIO_WritePin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin, PinState);
    status = RV_SUCCESS;
    #ifdef GPIO_MNGR_LOG_ENABLE
      DBG_LOG(GPIO_MODULE, "DIG_OUT_%d set state: %d", gpio_pin, PinState);
    #endif
    break;

  case GPIO_OUT_2:
    HAL_GPIO_WritePin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin, PinState);
    status = RV_SUCCESS;
    #ifdef GPIO_MNGR_LOG_ENABLE
      DBG_LOG(GPIO_MODULE, "DIG_OUT_%d set state: %d", gpio_pin, PinState);
    #endif
    break;

  case GPIO_OUT_3:
    HAL_GPIO_WritePin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].GPIO_Pin, PinState);
    status = RV_SUCCESS;
    #ifdef GPIO_MNGR_LOG_ENABLE
      DBG_LOG(GPIO_MODULE, "DIG_OUT_%d set state: %d", gpio_pin, PinState);
    #endif
    break;

  default:
    break;
  }

  if (RV_SUCCESS == status)
  {
    //gpio_io_state[gpio_pin] = PinState;
    //TODO: flash_set_pin_state();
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
  uint32_t timestamp = 0;

  for (size_t i = GPIO_IN_0; i <= GPIO_IN_3; i++)
  {
    switch (gpio_hndlr_data[i].gpio_bhwr)
    {
    case GPIO_BHWR_BY_TIME:
        timestamp = pdTICKS_TO_MS(xTaskGetTickCount());
        if((gpio_hndlr_data[i].input_start_time + gpio_hndlr_data[i].timeout) < timestamp)
        {
          gpio_hndlr_data[i].input_start_time = timestamp;
          get_input_gpio_state(i, &pin_state);
          gpio_hndlr_data[i].PinState = pin_state;
          #ifdef GPIO_MNGR_LOG_ENABLE
            DBG_WRN(GPIO_MODULE, "Get input pin %d state %d by time", i - (GPIO_OUT_3 + 1), pin_state);
          #endif
          //TODO: set pin state in datarecord
        }
      break;

    case GPIO_BHWR_BY_CHANGE:
        get_input_gpio_state(i, &pin_state);

        if (gpio_hndlr_data[i].PinState != pin_state)
        {
          gpio_hndlr_data[i].PinState = pin_state;
          #ifdef GPIO_MNGR_LOG_ENABLE
            DBG_WRN(GPIO_MODULE, "Get input pin %d state %d by change", i - (GPIO_OUT_3 + 1), pin_state);
          #endif
          //TODO: set pin state in datarecord
        }
        
      break;

    default:
      break;
    }
  }
} 

static prepared_out_pin(gpio_handler_data_t gpio_data)
{
  uint32_t timestamp = 0;

  if (gpio_hndlr_data[gpio_data.io_pin].PinState != gpio_data.PinState)
  {
    update_output_pin_state(gpio_data.io_pin, gpio_data.PinState);
    gpio_mngr_update_data(gpio_data);

    //TODO: set pin state in datarecord

    if (gpio_data.gpio_bhwr != GPIO_BHWR_BY_TIME)
    {
      flash_set_gpio_settings(gpio_hndlr_data);
    }
    else
    {
      gpio_hndlr_data[gpio_data.io_pin].input_start_time = pdTICKS_TO_MS(xTaskGetTickCount());
    }
    
    #ifdef GPIO_MNGR_LOG_ENABLE
      DBG_WRN(GPIO_MODULE, "Set output pin %d state %d", gpio_data.io_pin, gpio_hndlr_data[gpio_data.io_pin].PinState);
    #endif
  }
}

static void output_pins_hndlr(void)
{
  GPIO_PinState pin_state = GPIO_PIN_RESET;
  uint32_t timestamp = 0;

  for (size_t i = GPIO_OUT_0; i <= GPIO_OUT_3; i++)
  {
    if (gpio_hndlr_data[i].gpio_bhwr == GPIO_BHWR_BY_TIME)
    {
      timestamp = pdTICKS_TO_MS(xTaskGetTickCount());
      if((gpio_hndlr_data[i].input_start_time + gpio_hndlr_data[i].timeout) < timestamp)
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

        #ifdef GPIO_MNGR_LOG_ENABLE
          DBG_WRN(GPIO_MODULE, "Set output pin %d state %d by time", i, gpio_hndlr_data[i].PinState);
        #endif
        //TODO: set pin state in datarecord
      }
    }
  }
} 

static void gpio_mngr_task(void *arg)
{
  init_gpio_state_after_start(gpio_hndlr_data);
  gpio_handler_data_t gpio_data;
  RV_t status = RV_FAILURE;

  for (;;)
  {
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
          prepared_out_pin(gpio_data);
          break;

        default:
          break;
        }
      }
    }

    input_pins_hndlr();
    output_pins_hndlr();

    osDelay(GPIO_MNGR_TASK_DELAY);
  }
}
