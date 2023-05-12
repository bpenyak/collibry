#include "string.h"

#include "can_control_mngr.h"


static RV_t set_can_data_record_to_slot(can_data_hndl_t datarecord);
static RV_t delete_can_data_record_from_slot(uint32_t msg_id);
static RV_t can_setting_init(void);
static void can_error_handler(can_error_type_t can_error);
static RV_t can_processing_data(can_data_t can_rx_data);
static void create_can_data_record(can_data_t can_data, can_slot_settings_t can_slot_setting, can_data_hndl_t *data_record);
static RV_t get_can_data_record_from_slot(can_data_hndl_t *datarecord);
static void create_msg_for_slot(uint8_t* source, uint8_t* destination, uint8_t bit_offset, uint8_t bit_count);
static bool can_slot_setting_validator(can_slot_settings_t settings);


static can_slot_settings_t can_slot_setting[CAN_SLOT_LENGH] = {CAN_SLOT_SETTINGS_INIT};
static can_data_hndl_t can_slot_handle[CAN_SLOT_LENGH] = {CAN_HANDLE_DATA_INIT};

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
	  osStatus_t status = get_msg_from_queue(get_canTxQueueHandler(), &can_tx_data, NULL, CAN_TX_QUEUE_MSG_TIMEOUT);
    if (status == osOK)
    {
      uint8_t msg_data[CAN_MAX_DATA_LEN];
      msgHeader.StdId = can_tx_data.msg_id;
      msgHeader.DLC = can_tx_data.msg_len;
      msgHeader.TransmitGlobalTime = DISABLE;
      msgHeader.RTR = CAN_RTR_DATA;
      msgHeader.IDE = CAN_ID_STD;
      uint32_t mailBoxNum = CAN_MAILBOX_NUM;
      
      for (uint8_t i = 0; i < can_tx_data.msg_len; i++)
      {
        msg_data[i] = can_tx_data.msg_data[i];
      }

      switch (can_tx_data.can_id)
      {
      case CAN_1:
        if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan1) != 0)
        {
          if (HAL_OK != HAL_CAN_AddTxMessage(&hcan1, &msgHeader, msg_data, &mailBoxNum))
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
          if (HAL_OK != HAL_CAN_AddTxMessage(&hcan2, &msgHeader, msg_data, &mailBoxNum))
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
  RV_t status;
  can_data_hndl_t can_slot_data = CAN_HANDLE_DATA_INIT;

  can_setting_init();

  for(;;)
  {
	  status = get_msg_from_queue(get_can1RxQueueHandler(), &can_rx_data, NULL, CAN_1_RX_QUEUE_MSG_TIMEOUT);
    if (RV_SUCCESS == status)
    {
      /* for testing */
      if (RV_SUCCESS == can_processing_data(can_rx_data))
      {
        can_slot_data.msg_id = can_rx_data.msg_id;
        if (RV_SUCCESS == get_can_data_record_from_slot(&can_slot_data))
        {
          HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
        }
      }
      /* end test */
    }

    status = get_msg_from_queue(get_can2RxQueueHandler(), &can_rx_data, NULL, CAN_2_RX_QUEUE_MSG_TIMEOUT);
    if (RV_SUCCESS == status)
    {
      /* for testing */
      if (RV_SUCCESS == can_processing_data(can_rx_data))
      {
        can_slot_data.msg_id = can_rx_data.msg_id;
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
  .can_id = CAN_2,
  .msg_id = 0x250,
  .start_bit = 0,
  .stop_bit = 8,
  .collection_type = CAN_COLLECT_BY_TIME,
  .frequency_ms = 5000,
  };

  can_slot_settings_t can_slot_settings_1 = {
  .can_id = CAN_1,
  .msg_id = 0x650,
  .start_bit = 0,
  .stop_bit = 1,
  .collection_type = CAN_COLLECT_BY_CHANGE,
  .frequency_ms = 1000,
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
  can_data_hndl_t data_record = CAN_HANDLE_DATA_INIT;
  uint8_t comparing_msg[CAN_MAX_DATA_LEN] = {0};
  uint8_t bit_count = 0;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    // Finding settings fof this can frame
    if ((can_slot_setting[i].msg_id == can_rx_data.msg_id) 
        && (can_slot_setting[i].can_id == can_rx_data.can_id))
    {
      // Checking if daa exist in slot
      data_record.msg_id = can_rx_data.msg_id;
      if (RV_SUCCESS != get_can_data_record_from_slot(&data_record))
      {
        //Record not exist. Create data record and exit
        create_can_data_record(can_rx_data, can_slot_setting[i], &data_record);
        status = set_can_data_record_to_slot(data_record);
        break;
      }
      else  // Processing data if data record exist
      {
        switch (can_slot_setting[i].collection_type)
        {
        case CAN_COLLECT_BY_CHANGE:
          bit_count = (data_record.stop_bit - data_record.start_bit);
          create_msg_for_slot(can_rx_data.msg_data, comparing_msg, data_record.start_bit, bit_count);
          if( 0 != memcmp(&data_record.msg_data, &comparing_msg, sizeof(data_record.msg_data))) 
          {
            memset(&data_record.msg_data, 0 , sizeof(data_record.msg_data));
            create_can_data_record(can_rx_data, can_slot_setting[i], &data_record);
            status = set_can_data_record_to_slot(data_record);
          }
          break;

        case CAN_COLLECT_BY_TIME:
          //check previous messages time
          if (((can_rx_data.epoch_time - data_record.epoch_time) * 1000) >=  can_slot_setting[i].frequency_ms) // TOTO: remove convert seconds to millisecomds
          {
            memset(&data_record.msg_data, 0 , sizeof(data_record.msg_data));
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
      memset(&data_record, 0 , sizeof(can_data_hndl_t));
      break; // exit from IF state
    }
  }
  return status;
}

static void create_msg_for_slot(uint8_t* source, uint8_t* destination, uint8_t bit_offset, uint8_t bit_count) 
{
    uint8_t start_byte = bit_offset / 8;
    uint8_t start_bit = bit_offset % 8;
    uint8_t byte_count = (bit_offset + bit_count + 7) / 8 - start_byte;

    for (uint8_t i = 0; i < byte_count; i++) {
        uint8_t source_byte = source[start_byte + i];
        uint8_t dest_byte = destination[i];

        for (uint8_t j = start_bit; j < 8 && bit_count > 0; j++, bit_count--) {
            uint8_t bit_value = (source_byte >> j) & 0x01;
            dest_byte |= (bit_value << (j - start_bit));
        }

        destination[i] = dest_byte;
        start_bit = 0; 
    }
}

static void create_can_data_record(can_data_t can_data, can_slot_settings_t can_slot_setting, can_data_hndl_t *data_record)
{
  data_record->can_id = can_data.can_id;
  data_record->msg_id = can_data.msg_id;
  data_record->start_bit = can_slot_setting.start_bit;
  data_record->stop_bit = can_slot_setting.stop_bit;
  uint8_t bit_lenght = (data_record->stop_bit - data_record->start_bit);
  create_msg_for_slot(can_data.msg_data, data_record->msg_data, can_slot_setting.start_bit, bit_lenght);
  data_record->epoch_time = can_data.epoch_time;
  data_record->datetime = can_data.datetime;

}

static RV_t get_can_data_record_from_slot(can_data_hndl_t *datarecord)
{
  RV_t status = RV_FAILURE;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_handle[i].msg_id == datarecord->msg_id)
    {
      memcpy(datarecord, &can_slot_handle[i], sizeof(can_data_hndl_t));
      status = RV_SUCCESS;
      break;
    }
  }

  return status;
}

static RV_t set_can_data_record_to_slot(can_data_hndl_t datarecord)
{
  RV_t status = RV_FAILURE;
  bool data_is_update = false;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_handle[i].msg_id == datarecord.msg_id)
    {
      memcpy(&can_slot_handle[i], &datarecord, sizeof(can_data_hndl_t));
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
      if (CAN_UNDEF == can_slot_handle[i].msg_id)
      {
        memcpy(&can_slot_handle[i], &datarecord, sizeof(can_data_hndl_t));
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
  can_data_hndl_t can_slot_handle_def = CAN_HANDLE_DATA_INIT;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_handle[i].msg_id == msg_id)
    {
      memcpy(&can_slot_handle[i], &can_slot_handle_def, sizeof(can_data_hndl_t));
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

static bool can_slot_setting_validator(can_slot_settings_t settings)
{ 
  RV_t status = RV_SUCCESS;

  if((settings.can_id < CAN_UNDEF) || (settings.can_id > CAN_MAX_VAL))
  {
    status |= RV_FAILURE;
  }

  switch (settings.can_id)
  {
  case CAN_1:
    if ((settings.msg_id > CAN_1_ID_END) || (settings.msg_id < CAN_1_ID_START))
    {
      status |= RV_FAILURE;
    }
    break;

  case CAN_2:
    if ((settings.msg_id > CAN_2_ID_END) || (settings.msg_id < CAN_2_ID_START))
    {
      status |= RV_FAILURE;
    }
    break;  
  default:
    status |= RV_FAILURE;
    break;
  }

  if (settings.stop_bit > CAN_MAX_DATA_BIT - 1)
  {
    status |= RV_FAILURE;
  }
  
  if (settings.collection_type > CAN_COLLECT_TYPE_COUNT)
  {
    status |= RV_FAILURE;
  }

  if ((settings.frequency_ms < CAN_MIN_COLLECT_TIME_MS) || (settings.frequency_ms > CAN_MAX_COLLECT_TIME_MS))
  {
    status |= RV_FAILURE;
  }

  return status;
}

RV_t can_ctrl_set_settings_to_slot(can_slot_settings_t datasettings)
{
  RV_t status = RV_FAILURE;
  bool data_is_update = false;

  for (size_t i = 0; i < CAN_SLOT_LENGH; i++)
  {
    /* if datarecord exist */
    if (can_slot_setting[i].msg_id == datasettings.msg_id)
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
      if (CAN_UNDEF == can_slot_setting[i].msg_id)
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

RV_t can_ctrl_delete_settings_from_slot(uint16_t slot_number)
{
  RV_t status = RV_FAILURE;
  can_slot_settings_t can_slot_settings_def = CAN_SLOT_SETTINGS_INIT;
  can_data_hndl_t can_slot_handle_def = CAN_HANDLE_DATA_INIT;

  if (slot_number < CAN_SLOT_LENGH)
  {
    uint16_t i = slot_number;
    // delete data from can_slot_setting array
    for (; i < CAN_SLOT_LENGH; i++)
    {
      if(can_slot_setting[slot_number+1].is_init) 
      {
        memcpy(&can_slot_setting[slot_number], &can_slot_setting[slot_number+1], sizeof(can_slot_settings_t));
      }else
      {
        memcpy(&can_slot_setting[slot_number], &can_slot_settings_def, sizeof(can_slot_settings_t));
        break;
      }
    }

    // delete data from can_slot_handle array
    i = slot_number;
    for (; i < CAN_SLOT_LENGH; i++)
    {
      if(can_slot_handle[slot_number+1].is_init) 
      {
        memcpy(&can_slot_handle[slot_number], &can_slot_handle[slot_number+1], sizeof(can_data_hndl_t));
      }else
      {
        memcpy(&can_slot_handle[slot_number], &can_slot_handle_def, sizeof(can_data_hndl_t));
        break;
      }
    }
    status = RV_SUCCESS;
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

  status = can_setting_init();
  
  CanTxTaskHandle = osThreadNew(canTxTaskHndlr, NULL, &canTxTask_attributes);
  CanRxTaskHandle = osThreadNew(canRxTaskHndlr, NULL, &canRxTask_attributes);

  if ((CanTxTaskHandle == NULL)
      && (CanRxTaskHandle == NULL))
  {
    status = RV_FAILURE;
  }
  return status;
}

RV_t can_ctrl_deinit(void)
{
  RV_t status = RV_SUCCESS;

  status = can_ctrl_delete_all_settings_from_slots();
  vTaskDelete(CanTxTaskHandle);
  vTaskDelete(CanRxTaskHandle);
 
  return status;
}
