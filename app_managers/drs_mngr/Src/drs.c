#include "drs.h"


/* Definitions for CAN TX  queue*/
static osMessageQueueId_t DataRecordQueueHandle;

const osMessageQueueAttr_t DataRecordQueueHandle_attributes = {
  .name = "DataRecordQueue"
};

osMessageQueueId_t get_data_record_queue_hndlr(void)
{
  return DataRecordQueueHandle;
}

RV_t drs_init(void)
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
    DataRecordQueueHandle = osMessageQueueNew (DRS_QUEUE_LENGHT, sizeof(data_record_t), &DataRecordQueueHandle_attributes);

    if (NULL != DataRecordQueueHandle)
    {
      status = RV_SUCCESS;
    } 

  } while (0);

  return status;
}

static void drs_deinit(void)
{
  static bool is_deinit = false;

  do
  {
    if (is_deinit)
    {
      break;
    }

    is_deinit = true;
    vQueueDelete(DataRecordQueueHandle);
  } while (0);
  
}