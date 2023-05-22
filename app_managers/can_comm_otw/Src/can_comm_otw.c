#include "can_comm_otw.h"

#include "string.h"

const osThreadAttr_t canOTWTask_attributes = {
  .name = OTW_TASK_NAME,
  .stack_size = OTW_TASK_STACK_SIZE,
  .priority = OTW_TASK_PRIORITY,
};

osThreadId_t CanOTWTaskHandle;

otw_data_t otw_data = OTW_DATA_INIT;


static void otw_request_hndlr(otw_data_t *otw_data)
{
  RV_t status = RV_FAILURE;
  rtc_datetime_t datetime = {0};

  if (OTW_REQUEST_ALLOW == otw_data->otw_status)
  {
    status = can_data_xmtr_send(otw_data->can_data);
    if (status == RV_SUCCESS) // Request to BMS transmited successful
    {
      otw_data->otw_status = OTW_RESPONCE_ALLOW;
      get_datetime(&datetime);
      otw_data->can_data.epoch_time = RTC_ToEpoch(&datetime.time, &datetime.date);
    }
  }

}

static void otw_responce_hndlr(otw_data_t *otw_data)
{
  RV_t status = RV_FAILURE;

  if (OTW_RESPONCE_ALLOW == otw_data->otw_status)
  {
    status = get_msg_from_queue(get_canOTWRxQueueHandler(), &otw_data->can_data, NULL, OTW_MSG_TIMEOUT);
    if (status == RV_SUCCESS) // Responce from BMS received successful
    {
      // TODO: processing responce data. Create SMS
      otw_data->otw_status = OTW_NO_OPERATIONS;
    }
  }
}

static void otw_wait_data_hndlr(otw_data_t *otw_data)
{
  rtc_datetime_t datetime = {0};
  uint32_t epoch_time = 0;

  get_datetime(&datetime);
  epoch_time = RTC_ToEpoch(&datetime.time, &datetime.date);

  if (OTW_WAIT_TIME_MS < ((epoch_time - otw_data->can_data.epoch_time) * 1000))
  {
    otw_data->otw_status = OTW_NO_OPERATIONS;
  }
}


void canOTWTaskHndlr(void *argument)
{

  for(;;)
  {	
    otw_request_hndlr(&otw_data);
    otw_responce_hndlr(&otw_data);
    otw_wait_data_hndlr(&otw_data);

    osDelay(OTW_TASK_DELAY_MS);
  }
  /* USER CODE END */
}

RV_t OTW_init(void)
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

    CanOTWTaskHandle = osThreadNew(canOTWTaskHndlr, NULL, &canOTWTask_attributes);

    if ((CanOTWTaskHandle == NULL))
    {
      status = RV_FAILURE;
    }
  } while (0);

  DBG_LOG("","can_OTW_init");
  return status;
}

RV_t otw_set_request_data(can_data_t can_data)
{
  RV_t status = RV_FAILURE;
  
  if (OTW_NO_OPERATIONS == otw_data.otw_status)
  {
    memcpy(&otw_data.can_data, &can_data, sizeof(can_data_t));
    otw_data.otw_status = OTW_REQUEST_ALLOW;
    status = RV_SUCCESS;
  }
  
  return status;
}
