#include "aws_data_mngr.h"
#include "string.h"

static void AwsDataMngrTaskHndlr(void *argument);
static uint16_t get_start_index_substr_in_str(uint8_t *str, uint8_t *substr);
static uint16_t get_number_for_start_addres(uint8_t *str, uint16_t index);

/* Definitions for AwsDataTaskHandle */
const osThreadAttr_t AwsDataTask_attributes = {
  .name = AWS_DATA_MNGR_TASK_NAME,
  .stack_size = AWS_DATA_MNGR_TASK_STACK_SIZE,
  .priority = AWS_DATA_MNGR_TASK_PRIORITY,
};

osThreadId_t AwsDataTaskHandle;

/* Definitions for AwsDataMngrQueueHandle */
static QueueHandle_t xAwsDataQueue;                 
static StaticQueue_t xDataBuffer;
static uint8_t AwsDatageBuff[AWS_DATA_MNGR_QUEUE_LENGHT * sizeof(aws_data_mngr_t)];

RV_t aws_data_mngr_init(void)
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

    AwsDataTaskHandle = osThreadNew(AwsDataMngrTaskHndlr, NULL, &AwsDataTask_attributes);
    xAwsDataQueue = xQueueCreateStatic(AWS_DATA_MNGR_QUEUE_LENGHT, sizeof(aws_data_mngr_t), &(AwsDatageBuff[0]), &xDataBuffer);

    if ((NULL == xAwsDataQueue) 
      ||(NULL == AwsDataTaskHandle))
    {
      status = RV_FAILURE;
    }
    else
    {
      status = RV_SUCCESS;
    }
  } while (0);

  #ifdef AWS_DATA_MNGR_LOG_ENABLE
  DBG_LOG(CAN_CTRL_MODULE, "CAN Control init completed");
  #endif

  return status;
}

RV_t aws_data_mngr_deinit(void)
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
    vTaskDelete(AwsDataTaskHandle);
    status = RV_SUCCESS;

  } while (0);
   
  return status;
}

RV_t aws_data_set_to_queue(aws_data_mngr_t aws_data)
{
  RV_t status;
  status = set_msg_to_queue((osMessageQueueId_t)xAwsDataQueue, &aws_data, AWS_DATA_QUEUE_MSG_PRIOR, AWS_DATA_TX_QUEUE_MSG_TIMEOUT);
  return status;
}

RV_t aws_data_mngr_check_topic_name(uint8_t *data)
{
  RV_t status = RV_FAILURE;

  if (NULL != strstr(data, TM_DEVICE_NAME))
  {
    status = RV_SUCCESS;
  }
  return status;
}

static RV_t aws_data_get_from_queue(void *msg_ptr)
{
  RV_t status;
  assert_param(msg_ptr);

	status = osMessageQueueGet((osMessageQueueId_t)xAwsDataQueue, msg_ptr, 0, AWS_DATA_TX_QUEUE_MSG_TIMEOUT);
  return status;
}

static uint16_t get_start_index_substr_in_str(uint8_t *str, uint8_t *substr)
{
  uint64_t start_str_addr = 0;
  uint64_t start_sub_str_addr = 0;
  uint16_t index = 0;

  start_str_addr = str;
  start_sub_str_addr = strstr(str, substr);

  if (start_sub_str_addr >= start_str_addr)
  {
    index = start_sub_str_addr - start_str_addr;
  }

  return index;
}

static uint16_t get_number_for_start_addres(uint8_t *str, uint16_t index)
{
  uint16_t temp_index = 0;
  uint16_t digit = 0;
  char number[3] = {0};

  temp_index = index;
  for (size_t i = 0; str[temp_index] != AWS_DATA_MSG_STR_TERMINATOR; i++)
  {
    number[i] =  str[temp_index];
    temp_index++;
  }
  digit = atoi(number);
  return digit;
}

static aws_data_msg_type_t get_msg_type(aws_data_mngr_t *msg)
{
  aws_data_msg_type_t msg_type = AWS_DATA_MSG_TYPE_MAX_SIZE;
  
  uint16_t index = 0;

  index = get_start_index_substr_in_str(msg->payload, AWS_DATA_MSG_TYPE_STR);

  if (index >=0)
  {
    index += strlen(AWS_DATA_MSG_TYPE_STR);
    msg_type = (aws_data_msg_type_t)get_number_for_start_addres(msg->payload, index);
  }
  return msg_type;
}

RV_t aws_data_mngr_check_msg_integrity(aws_data_mngr_t *msg)
{
  RV_t status = RV_FAILURE;

  if ((NULL != strstr(msg->payload, AWS_DATA_MSG_START_STR))
    &&(NULL != strstr(msg->payload, AWS_DATA_MSG_END_STR)))
  {
    status = RV_SUCCESS;
  }
  
  return status;
}

static void AwsDataMngrTaskHndlr(void *argument)
{
  aws_data_mngr_t aws_data = {0};
  aws_data_msg_type_t msg_type = AWS_DATA_MSG_TYPE_MAX_SIZE;

  for(;;)
  {
    if (RV_SUCCESS == aws_data_get_from_queue(&aws_data))
    {
      if (RV_SUCCESS == aws_data_mngr_check_msg_integrity(&aws_data))
      {
        msg_type = get_msg_type(&aws_data);
      }
    }
    osDelay(AWS_DATA_MNGR_TASK_DELAY_MS);
  }
}
