#include "sys_evt_mngr.h"
#include "sd_card_mngr.h"
#include <string.h>


//#include "stm32f7xx_hal_iwdg.h"

#define SYS_EVT_MODULE      "SYSE"

static void sys_evt_task(void *arg);
static void hw_watchdog_init(void);

static osMessageQueueId_t sys_evt_queue_handle;
const osMessageQueueAttr_t sys_evt_queue_attributes = {
    .name = "sys_evt_queue"
};

IWDG_HandleTypeDef * pxHwndIwdg = NULL;

// Definitions for sys event card task
osThreadId_t sys_evt_task_handle;
/* Definitions for Task */
const osThreadAttr_t sys_evt_task_attributes = {
    .name = "sys_evt_task",
    .stack_size = SYS_EVT_TASK_SIZE,
    .priority = osPriorityLow,
};

osMessageQueueId_t get_sys_evt_queue_hndlr(void)
{
    return sys_evt_queue_handle;
}

RV_t sys_evt_mngr_init(void)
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

    #if USING_IWDT
    hw_watchdog_init();
    #endif

    sys_evt_queue_handle = osMessageQueueNew(SYS_EVT_QUEUE_LENGHT, sizeof(sys_evt_t), &sys_evt_queue_attributes);
    if (NULL == sys_evt_queue_handle)
    {
        break;
    } 

    sys_evt_task_handle = osThreadNew(sys_evt_task, NULL, &sys_evt_task_attributes);
    if (NULL == sys_evt_task_handle)
    {
        break;
    }
    status = RV_SUCCESS;

#ifdef SYS_EVT_LOG_ENABLE
    DBG_LOG(SYS_EVT_MODULE, "System event handler module inited");
#endif

  } while (0);

 return status; 
}

RV_t sys_evt_mngr_deinit(void)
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

    vTaskDelete(sys_evt_task_handle);
    vQueueDelete(sys_evt_queue_handle);
#ifdef SYS_EVT_LOG_ENABLE
    DBG_LOG(SYS_EVT_MODULE, "System event handler module deinited");
#endif
    status = RV_SUCCESS;

  } while (0);

 return status; 
}

RV_t sys_evt_mngr_send_to_queue(sys_evt_t sys_evt_data)
{
  RV_t status;
  status = set_msg_to_queue(get_sys_evt_queue_hndlr(), &sys_evt_data, SYS_EVT_MSG_PRIOR, SYS_EVT_TX_QUEUE_MSG_TIMEOUT);
  return status;
}

void pet_watchdog(void)
{
  if( pxHwndIwdg != NULL )
  {
    HAL_IWDG_Refresh( pxHwndIwdg );
  }
}

static void sys_evt_task(void *arg)
{
  sys_evt_t event_data = {0};

  for (;;)
  {
    #if USING_IWDT
    pet_watchdog();
    #endif

    RV_t status = get_msg_from_queue(get_sys_evt_queue_hndlr(), &event_data, NULL, SYS_EVT_QUEUE_MSG_TIMEOUT);
    if (status == RV_SUCCESS)
    {
      switch (event_data.system_event)
      {
      case SYS_REBOOT:
          HAL_NVIC_SystemReset();
        break;
      
      default:
        break;
      }

    }
    osDelay(SD_CARD_TASK_DELAY);
  }
}

static void hw_watchdog_init(void)
{
    HAL_StatusTypeDef xResult = HAL_OK;
    // PR: IWDG_PRESCALER_4 = 0...
    //     IWDG_PRESCALER_256 = 6
    // Reload = (Time(ms)*32000 / (4*2^PR*1000))-1 
    /* Set timeout to 10 seconds */

    static IWDG_HandleTypeDef xIwdgHandle =
    {
      .Instance       = IWDG,
      .Init.Prescaler = IWDG_PRESCALER_256,
      .Init.Window    = IWDG_WINDOW_DISABLE,
      .Init.Reload    = 1249,
    };

    xResult = HAL_IWDG_Init( &xIwdgHandle );

    configASSERT( xResult == HAL_OK );

    if( xResult == HAL_OK )
    {
      pxHwndIwdg = &xIwdgHandle;
    }

}
