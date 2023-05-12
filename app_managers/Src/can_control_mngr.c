#include "string.h"

#include "can_control_mngr.h"


static RV_t set_can_data_record_to_slot(can_slot_data_t datarecord);
static RV_t delete_can_data_record_from_slot(uint32_t msg_id);
static RV_t can_setting_init(void);
static RV_t can_queue_init(void);
static void can_queue_deinit(void);
static void can_error_handler(can_error_type_t can_error);
static RV_t can_processing_data(can_data_t can_rx_data);
static void create_can_data_record(can_data_t can_data, can_slot_settings_t can_slot_setting, can_slot_data_t *data_record);
static RV_t get_can_data_record_from_slot(can_slot_data_t *datarecord);
static void create_msg_for_slot(uint8_t* source, uint8_t* destination, uint8_t bitOffset, uint8_t bitCount);


static can_slot_settings_t can_slot_setting[CAN_SLOT_LENGH] = {CAN_SLOT_SETTINGS_INIT};
static can_slot_data_t can_slot_data[CAN_SLOT_LENGH] = {CAN_SLOT_DATA_INIT};

/* Definitions for canTxTask */
const osThreadAttr_t canTxTask_attributes = {
  .name = CAN_TX_TASK_NAME,
  .stack_size = CAN_TX_TASK_STACK_SIZE,
  .priority = CAN_TX_TASK_PRIORITY,
};

osThreadId_t CanTxTaskHandle;

/* Definitions for canRxTask */
const osThreadAttr_t canRxTask_attributes = {
  .name = CAN_RX_TASK_NAME,
  .stack_size = CAN_RX_TASK_STACK_SIZE,
  .priority = CAN_RX_TASK_PRIORITY,
};

osThreadId_t CanRxTaskHandle;


void canTxTaskHndlr(void *argument)
{
  can_data_t can_tx_data;
  CAN_TxHeaderTypeDef msgHeader;

  for(;;)
  {
	  osStatus_t status = osMessageQueueGet(get_canTxQueueHandler(), &can_tx_data, NULL, CAN_TX_QUEUE_MSG_TIMEOUT);
    if (status == osOK)
    {
      uint8_t msgData[CAN_MAX_DATA_LEN];
      msgHeader.StdId = can_tx_data.msgId;
      msgHeader.DLC = can_tx_data.msgLen;
      msgHeader.TransmitGlobalTime = DISABLE;
      msgHeader.RTR = CAN_RTR_DATA;
      msgHeader.IDE = CAN_ID_STD;
      uint32_t mailBoxNum = CAN_MAILBOX_NUM;
      
      for (uint8_t i = 0; i < can_tx_data.msgLen; i++)
      {
        msgData[i] = can_tx_data.msgData[i];
      }

      switch (can_tx_data.canNum)
      {
      case CAN_1:
        if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan1) != 0)
        {
          if (HAL_OK != HAL_CAN_AddTxMessage(&hcan1, &msgHeader, msgData, &mailBoxNum))
          {
            can_error_handler(CAN_ADD_TX_MESSAGE_ERR);
          }
        }
        else
        {
          can_error_handler(CAN_MAILBOX_FREE_LEVEL_ERR);
        }
        break;

      case CAN_2:
        if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan2) != 0)
        {
          if (HAL_OK != HAL_CAN_AddTxMessage(&hcan2, &msgHeader, msgData, &mailBoxNum))
          {
            can_error_handler(CAN_ADD_TX_MESSAGE_ERR);
          }
        }
        else
        {
          can_error_handler(CAN_MAILBOX_FREE_LEVEL_ERR);
        }
        break;

      default:
        break;
      }
    }
    osDelay(CAN_TX_TASK_DELAY_MS);
  }
  /* USER CODE END */
}

void canRxTaskHndlr(void *argument)
{
  can_data_t can_rx_data = {0};
  osStatus_t status;
  can_slot_data_t can_slot_data = CAN_SLOT_DATA_INIT;

  can_setting_init();

  for(;;)
  {
	  status = osMessageQueueGet(get_can1RxQueueHandler(), &can_rx_data, NULL, CAN_1_RX_QUEUE_MSG_TIMEOUT);
    if (status == osOK)
    {
      /* for testing */
      if (RV_SUCCESS == can_processing_data(can_rx_data))
      {
        can_slot_data.msgId = can_rx_data.msgId;
        if (RV_SUCCESS == get_can_data_record_from_slot(&can_slot_data))
        {
          HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
        }
      }
      /* end test */
    }

    status = osMessageQueueGet(get_can2RxQueueHandler(), &can_rx_data, NULL, CAN_2_RX_QUEUE_MSG_TIMEOUT);
    if (status == osOK)
    {
      /* for testing */
      if (RV_SUCCESS == can_processing_data(can_rx_data))
      {
        can_slot_data.msgId = can_rx_data.msgId;
        if (RV_SUCCESS == get_can_data_record_from_slot(&can_slot_data))
        {
          HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
        }
      }
      /* end test */
    }
  osDelay(CAN_RX_TASK_DELAY_MS);
  }
}

static RV_t can_setting_init(void)
{
  RV_t status = RV_SUCCESS;

   can_slot_settings_t can_slot_settings_0 = {
  .canNum = CAN_2,
  .msgId = 0x250,
  .startBit = 0,
  .stopBit = 8,
  .collectionType = CAN_COLLECT_BUY_TIME,
  .frequencyInMs = 5000,
  };

  can_slot_settings_t can_slot_settings_1 = {
  .canNum = CAN_1,
  .msgId = 0x650,
  .startBit = 0,
  .stopBit = 1,
  .collectionType = CAN_COLLECT_BUY_CHANGE,
  .frequencyInMs = 1000,
  };

  // TODO: add init settings from FLASH memory
  status |= can_ctrl_set_settings_to_slot(can_slot_settings_0);
  status |= can_ctrl_set_settings_to_slot(can_slot_settings_1);

  if (RV_SUCCESS != status)
  {
    can_error_handler(CAN_SETTINGS_INIT_ERR);
  }
  return status;
}

static RV_t can_processing_data(can_data_t can_rx_data)
{
  RV_t status = RV_FAILURE;
  can_slot_data_t data_record = CAN_SLOT_DATA_INIT;
  uint8_t comparing_msg[CAN_MAX_DATA_LEN] = {0};
  uint8_t bit_count = 0;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    // Finding settings fof this can frame
    if ((can_slot_setting[i].msgId == can_rx_data.msgId) 
        && (can_slot_setting[i].canNum == can_rx_data.canNum)
        && ((CAN_UNDEF < can_rx_data.canNum) && (CAN_MAX_VAL > can_rx_data.canNum)))
    {
      // Checking if daa exist in slot
      data_record.msgId = can_rx_data.msgId;
      if (RV_SUCCESS != get_can_data_record_from_slot(&data_record))
      {
        //Record not exist. Create data record and exit
        create_can_data_record(can_rx_data, can_slot_setting[i], &data_record);
        status = set_can_data_record_to_slot(data_record);
        break;
      }
      else  // Processing data if data record exist
      {
        switch (can_slot_setting[i].collectionType)
        {
        case CAN_COLLECT_BUY_CHANGE:
          bit_count = (data_record.stopBit - data_record.startBit);
          create_msg_for_slot(can_rx_data.msgData, comparing_msg, data_record.startBit, bit_count);
          if( 0 != memcmp(&data_record.msgData, &comparing_msg, sizeof(data_record.msgData))) 
          {
            memset(&data_record.msgData, 0 , sizeof(data_record.msgData));
            create_can_data_record(can_rx_data, can_slot_setting[i], &data_record);
            status = set_can_data_record_to_slot(data_record);
          }
          break;

        case CAN_COLLECT_BUY_TIME:
          //check previous messages time
          if (((can_rx_data.epochTime - data_record.epochTime) * 1000) >=  can_slot_setting[i].frequencyInMs) // TOTO: remove convert seconds to millisecomds
          {
            memset(&data_record.msgData, 0 , sizeof(data_record.msgData));
            create_can_data_record(can_rx_data, can_slot_setting[i], &data_record);
            status = set_can_data_record_to_slot(data_record); 
          }
          break;
        default:
          can_error_handler(CAN_DATA_COLLECT_TYPE_ERR);
          break;
        }
      }
      memset(comparing_msg, 0, sizeof(comparing_msg));
      memset(&data_record, 0 , sizeof(can_slot_data_t));
      break; // exit from IF state
    }
  }
  return status;
}

static void create_msg_for_slot(uint8_t* source, uint8_t* destination, uint8_t bitOffset, uint8_t bitCount) 
{
    uint8_t startByte = bitOffset / 8;
    uint8_t startBit = bitOffset % 8;
    uint8_t byteCount = (bitOffset + bitCount + 7) / 8 - startByte;

    for (uint8_t i = 0; i < byteCount; i++) {
        uint8_t sourceByte = source[startByte + i];
        uint8_t destByte = destination[i];

        for (uint8_t j = startBit; j < 8 && bitCount > 0; j++, bitCount--) {
            uint8_t bitValue = (sourceByte >> j) & 0x01;
            destByte |= (bitValue << (j - startBit));
        }

        destination[i] = destByte;
        startBit = 0; 
    }
}

static void create_can_data_record(can_data_t can_data, can_slot_settings_t can_slot_setting, can_slot_data_t *data_record)
{
  data_record->canNum = can_data.canNum;
  data_record->msgId = can_data.msgId;
  data_record->startBit = can_slot_setting.startBit;
  data_record->stopBit = can_slot_setting.stopBit;
  uint8_t bit_lenght = (data_record->stopBit - data_record->startBit);
  create_msg_for_slot(can_data.msgData, data_record->msgData, can_slot_setting.startBit, bit_lenght);
  data_record->epochTime = can_data.epochTime;
  data_record->datetime = can_data.datetime;

}

static RV_t get_can_data_record_from_slot(can_slot_data_t *datarecord)
{
  RV_t status = RV_FAILURE;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_data[i].msgId == datarecord->msgId)
    {
      memcpy(datarecord, &can_slot_data[i], sizeof(can_slot_data_t));
      status = RV_SUCCESS;
      break;
    }
  }

  return status;
}

static RV_t set_can_data_record_to_slot(can_slot_data_t datarecord)
{
  RV_t status = RV_FAILURE;
  bool data_is_update = false;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_data[i].msgId == datarecord.msgId)
    {
      memcpy(&can_slot_data[i], &datarecord, sizeof(can_slot_data_t));
      status = RV_SUCCESS;
      data_is_update = true;
      break;
    }
  }
  /* if datarecord not exist */
  if (!data_is_update)
  {
    for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
    {
      if (CAN_UNDEF == can_slot_data[i].msgId)
      {
        memcpy(&can_slot_data[i], &datarecord, sizeof(can_slot_data_t));
        status = RV_SUCCESS;
        data_is_update = true;
        break;
      }
    }
  }

  if (status != RV_SUCCESS)
  {
    can_error_handler(CAN_SET_DATA_TO_SLOT_ERR);
  }
  return status;
}

static RV_t delete_can_data_record_from_slot(uint32_t msg_id)
{
  RV_t status = RV_FAILURE;
  can_slot_data_t can_slot_data_def = CAN_SLOT_DATA_INIT;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_data[i].msgId == msg_id)
    {
      memcpy(&can_slot_data[i], &can_slot_data_def, sizeof(can_slot_data_t));
      status = RV_SUCCESS;
      break;
    }
  }

  if (RV_SUCCESS != status)
  {
    can_error_handler(CAN_DELETE_RECORD_ERR);
  }
  
  return status;
}

static void can_error_handler(can_error_type_t can_error)
{
  // TODO: CAN error handling
}


RV_t can_ctrl_set_settings_to_slot(can_slot_settings_t datasettings)
{
  RV_t status = RV_FAILURE;
  bool data_is_update = false;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_setting[i].msgId == datasettings.msgId)
    {
      memcpy(&can_slot_setting[i], &datasettings, sizeof(can_slot_settings_t));
      status = RV_SUCCESS;
      data_is_update = true;
      break;
    }
  }
  /* if datarecord not exist */
  if (!data_is_update)
  {
    for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
    {
      if (CAN_UNDEF == can_slot_setting[i].msgId)
      {
        memcpy(&can_slot_setting[i], &datasettings, sizeof(can_slot_settings_t));
        status = RV_SUCCESS;
        data_is_update = true;
        break;
      }
    }
  }
  if (status != RV_SUCCESS)
  {
    can_error_handler(CAN_SET_SETTINGS_TO_SLOT_ERR);
  }
  return status;
}

RV_t can_ctrl_delete_settings_from_slot(uint32_t msg_id)
{
  RV_t status = RV_FAILURE;
  can_slot_settings_t can_slot_settings_def = CAN_SLOT_SETTINGS_INIT;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_setting[i].msgId == msg_id)
    {
    memcpy(&can_slot_setting[i], &can_slot_settings_def, sizeof(can_slot_settings_t));
    status = RV_SUCCESS;
      break;
    }
  }

  if (RV_SUCCESS != status)
  {
    can_error_handler(CAN_DELETE_SETTING_ERR);
  }

  return status;
}

RV_t can_ctrl_delete_all_settings_from_slots(void)
{
  RV_t status = RV_FAILURE;
  can_slot_settings_t can_slot_settings_def = CAN_SLOT_SETTINGS_INIT;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    memcpy(&can_slot_setting[i], &can_slot_settings_def, sizeof(can_slot_settings_t));
    status = RV_SUCCESS;
  }
  // TODO: add delete settings in FLASH memory

  return status;
}

RV_t can_ctrl_init(void)
{ 
  RV_t status = RV_SUCCESS;

  status |= can_setting_init();
  return status;
}

RV_t can_ctrl_deinit(void)
{
  RV_t status = RV_SUCCESS;

  can_ctrl_delete_all_settings_from_slots();
  return status;
}
