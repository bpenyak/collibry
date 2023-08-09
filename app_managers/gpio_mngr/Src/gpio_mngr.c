#include "gpio_mngr.h"
#include "string.h"
#include "qspi_mngr.h"

#include "flash_common.h"

#define GPIO_MODULE     "GPIO"

static void gpio_mngr_task(void *arg);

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


RV_t gpio_mngr_pin_set_state(gpio_io_t gpio_pin, GPIO_PinState PinState)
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

RV_t gpio_mngr_pin_get_state(gpio_io_t gpio_pin, GPIO_PinState *PinState)
{
  RV_t status = RV_FAILURE;

  if (gpio_pin < GPIO_IO_MAX_VAL)
  {
    *PinState = HAL_GPIO_ReadPin(gpio_port_data[gpio_pin].GPIO_PORT, gpio_port_data[gpio_pin].io_pin);
    DBG_LOG(GPIO_MODULE, "DIG_IO_PIN_%d get state: %d", gpio_pin, PinState);
    status = RV_SUCCESS;
  }
  
  if (RV_SUCCESS == status)
  {
    //gpio_io_state[gpio_pin] = *PinState;
  }
  
  return status;
}


static void gpio_mngr_task(void *arg)
{
  for (;;)
  {
    osDelay(GPIO_MNGR_TASK_DELAY);
  }
}
