#include <string.h>
#include "can_control_mngr.h"
#include "can_comm_otwc.h"
#include "flash_common.h"
#include "mem_helper.h"

#define CAN_CTRL_MODULE     "CCTR"

static RV_t can_processing_data(can_data_t can_rx_data);
static void create_hndl_data(can_data_t can_data, can_slot_settings_t can_slot_setting, can_data_hndl_t *hndl_data);
void create_msg_for_hndl_data(uint8_t *input_array, uint8_t *output_array, int start_bit, int bit_range);
static bool can_slot_setting_validator(can_slot_settings_t settings);
static RV_t get_can_hndl_data_from_slot(uint16_t slot_number, can_data_hndl_t *hndl_data);
static RV_t set_can_hndl_data_to_slot(uint16_t slot_number, can_data_hndl_t hndl_data);
static RV_t set_hndl_data_to_datarecord(can_data_hndl_t hndl_data, uint16_t setting_idx);

static can_slot_settings_t can_slot_setting[CAN_CTRL_SLOT_LENGH] = {CAN_CTRL_SLOT_SETTINGS_INIT};
static can_data_hndl_t can_slot_handle[CAN_CTRL_SLOT_LENGH] = {CAN_CTRL_HANDLE_DATA_INIT};
static RV_t flash_set_can_filter(can_slot_settings_t *can_filter_settings);
static RV_t flash_get_can_filter(can_slot_settings_t *can_filter_settings);


/* Definitions for canTxTask */
const osThreadAttr_t canTxTask_attributes = {
  .name = CAN_CTRL_TX_TASK_NAME,
  .stack_size = CAN_CTRL_TX_TASK_STACK_SIZE,
  .priority = CAN_CTRL_TX_TASK_PRIORITY,
};

osThreadId_t CanTxTaskHandle;

/* Definitions for canRxTask */
const osThreadAttr_t canRxTask_attributes = {
  .name = CAN_CTRL_RX_TASK_NAME,
  .stack_size = CAN_CTRL_RX_TASK_STACK_SIZE,
  .priority = CAN_CTRL_RX_TASK_PRIORITY,
};

osThreadId_t CanRxTaskHandle;


void canTxTaskHndlr(void *argument)
{
  can_data_t can_tx_data = {0};
  can_settings_t can_speed_settings = {0};
  CAN_TxHeaderTypeDef msgHeader;
  static uint8_t can_msg_counter = 0;

  for(;;)
  {
	  RV_t status = get_msg_from_queue(get_canTxQueueHandler(), &can_tx_data, NULL, CAN_TX_QUEUE_MSG_TIMEOUT);
    if (status == RV_SUCCESS)
    {
      can_msg_counter ++;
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
        if (get_tx_mailboxes_level(&hcan1) != 0)
        {
          if (RV_SUCCESS != can_transmite_message(&hcan1, &msgHeader, msg_data, &mailBoxNum))
          {
            //TODO: error handling
          }
        }
        else
        {
        	//TODO: error handling
        }
        break;

      case CAN_2:
        if (get_tx_mailboxes_level(&hcan2) != 0)
        {
          if (RV_SUCCESS != can_transmite_message(&hcan2, &msgHeader, msg_data, &mailBoxNum))
          {
        	  //TODO: error handling
          }
        }
        else
        {
        	//TODO: error handling
        }
        break;

      default:
        break;
      }
      
    }
    status = get_msg_from_queue(get_canSpeedQueueHandler(), &can_speed_settings, NULL, CAN_TX_QUEUE_MSG_TIMEOUT);
    if (status == RV_SUCCESS)
    {
      can_set_speed(can_speed_settings); 
    }
    osDelay(CAN_CTRL_TX_TASK_DELAY_MS);
  }
  /* USER CODE END */
}

void canRxTaskHndlr(void *argument)
{
  can_data_t can_rx_data = {0};
  RV_t status;


  for(;;)
  {
	  status = get_msg_from_queue(get_can1RxQueueHandler(), &can_rx_data, NULL, CAN_CTRL_1_RX_QUEUE_MSG_TIMEOUT);
    if (RV_SUCCESS == status)
    {
      status = can_processing_data(can_rx_data);
      if (RV_SUCCESS == status)
      {
        /* for testing */
        //HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
        /* end test */
      }
    }
    else
    {
      //HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
    }

    status = get_msg_from_queue(get_can2RxQueueHandler(), &can_rx_data, NULL, CAN_CTRL_2_RX_QUEUE_MSG_TIMEOUT);
    if (RV_SUCCESS == status)
    {
      status = can_processing_data(can_rx_data);
      if (RV_SUCCESS == status)
      {
        /* for testing */
        //HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
        /* end test */
      }
    }
    else
    {
      //HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
    }
    otwc_comm_handler(can_rx_data);
    osDelay(CAN_CTRL_RX_TASK_DELAY_MS);
  }
}

RV_t can_ctrl_init_filter(void)
{
  RV_t status = RV_SUCCESS;
  
  // can_slot_settings_t can_slot_settings_otw = {
  // .can_id = CAN_1,
  // .msg_id = 0x7E0,
  // .start_bit = 0,
  // .stop_bit = 8,
  // .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  // .frequency_ms = 1000,
  // };

  can_slot_settings_t can_slot_settings_1 = {
  .dr_id = 0,
  .can_id = CAN_1,
  .msg_id = 0x620,
  .start_bit = 0,
  .stop_bit = 63,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

   can_slot_settings_t can_slot_settings_2 = {
    .dr_id = 1,
    .can_id = CAN_1,
    .msg_id = 0x621,
    .start_bit = 0,
    .stop_bit = 55,
    .collection_type = CAN_CTRL_COLLECT_BY_TIME,
    .frequency_ms = 1000,
  };

  can_slot_settings_t can_slot_settings_3 = {
  .dr_id = 2,
  .can_id = CAN_1,
  .msg_id = 0x622,
  .start_bit = 0,
  .stop_bit = 55,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

   can_slot_settings_t can_slot_settings_4 = {
  .dr_id = 3,
  .can_id = CAN_1,
  .msg_id = 0x623,
  .start_bit = 0,
  .stop_bit = 47,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

   can_slot_settings_t can_slot_settings_5 = {
  .dr_id = 4,
  .can_id = CAN_1,
  .msg_id = 0x624,
  .start_bit = 0,
  .stop_bit = 47,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

   can_slot_settings_t can_slot_settings_6 = {
  .dr_id = 5,
  .can_id = CAN_1,
  .msg_id = 0x625,
  .start_bit = 0,
  .stop_bit = 63,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

   can_slot_settings_t can_slot_settings_7 = {
  .dr_id = 6,
  .can_id = CAN_1,
  .msg_id = 0x626,
  .start_bit = 0,
  .stop_bit = 55,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

  can_slot_settings_t can_slot_settings_8 = {
  .dr_id = 7,
  .can_id = CAN_1,
  .msg_id = 0x627,
  .start_bit = 0,
  .stop_bit = 47,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

  can_slot_settings_t can_slot_settings_9 = {
  .dr_id = 8,
  .can_id = CAN_1,
  .msg_id = 0x628,
  .start_bit = 0,
  .stop_bit = 47,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

  can_slot_settings_t can_slot_settings_10 = {
  .dr_id = 10,
  .can_id = CAN_1,
  .msg_id = 0x629,
  .start_bit = 0,
  .stop_bit = 55,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

  can_slot_settings_t can_slot_settings_11 = {
  .dr_id = 11,
  .can_id = CAN_1,
  .msg_id = 0x680,
  .start_bit = 0,
  .stop_bit = 23,
  .collection_type = CAN_CTRL_COLLECT_BY_CHANGE,
  .frequency_ms = 100,
  };

  can_slot_settings_t can_slot_settings_12 = {
  .dr_id = 12,
  .can_id = CAN_1,
  .msg_id = 0x681,
  .start_bit = 0,
  .stop_bit = 55,
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,
  .frequency_ms = 1000,
  };

  can_slot_settings_t can_slot_settings_13 = {
    .dr_id = 14,
    .can_id = CAN_1,
    .msg_id = 0x630,
    .start_bit = 0,
    .stop_bit = 63,
    .collection_type = CAN_CTRL_COLLECT_BY_TIME,
    .frequency_ms = 5000,
   };

// // TODO: add init settings from FLASH memory
//  status |= can_ctrl_set_settings_to_slot(can_slot_settings_otw);
//  status |= can_ctrl_set_settings_to_slot(can_slot_settings_0);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_1);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_2);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_3);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_4);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_5);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_6);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_7);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_8);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_9);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_10);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_11);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_12);
status |= can_ctrl_set_settings_to_slot(can_slot_settings_13);
//flash_get_can_filter(can_slot_setting);
  return status;
}

static RV_t can_check_receive_bit_lenght(can_data_t can_data, can_slot_settings_t can_slot_setting)
{
  RV_t status = RV_FAILURE;
  if (((can_data.msg_len * 8) - 1) >= can_slot_setting.stop_bit)
  {
    status = RV_SUCCESS;
  }
  else
  {
    #ifdef CAN_CTRL_LOG_ENABLE
    DBG_LOG(CAN_CTRL_MODULE, "Received data lenght not the same in can slot setting:ID: %X rx len: %d  set len: %d", can_data.msg_id, ((can_data.msg_len * 8) - 1), can_slot_setting.stop_bit);
    #endif
  }
  
  return status;
}


static RV_t can_processing_data(can_data_t can_rx_data)
{
  RV_t status = RV_FAILURE;
  can_data_hndl_t data_hndl = CAN_CTRL_HANDLE_DATA_INIT;
  uint8_t comparing_msg[CAN_MAX_DATA_LEN] = {0};
  uint8_t bit_count = 0;

  for (size_t i = 0; i < CAN_CTRL_SLOT_LENGH; i++)
  {
    // Finding settings for this can frame
    if (can_rx_data.msg_id == 0x622)
    {
      uint16_t test = can_rx_data.msg_id;
    }
    
    if ((can_slot_setting[i].msg_id == can_rx_data.msg_id) 
        && (can_slot_setting[i].can_id == can_rx_data.can_id))
    {
      if (RV_SUCCESS == can_check_receive_bit_lenght(can_rx_data, can_slot_setting[i]))
      {      
        status = RV_FAILURE;
        // Checking if exist in slot
        if (RV_SUCCESS != get_can_hndl_data_from_slot(i, &data_hndl))
        {
          //Record not exist. Create data record and exit
          create_hndl_data(can_rx_data, can_slot_setting[i], &data_hndl);
          data_hndl.is_init = CAN_CTRL_SLOT_INIT;
          status = set_can_hndl_data_to_slot(i, data_hndl);
          #ifdef CAN_CTRL_LOG_ENABLE
          DBG_LOG(CAN_CTRL_MODULE, "Receive init data: ID: %x", can_rx_data.msg_id);
          for (size_t i = 0; i < CAN_MAX_DATA_LEN; i++)
          {
            DBG_LOG(CAN_CTRL_MODULE, "[%d]: %x", i, can_rx_data.msg_data[i])
          }
          DBG_LOG(CAN_CTRL_MODULE, "Set init data to slot: ID: %x", data_hndl.msg_id);
          for (size_t i = 0; i < CAN_MAX_DATA_LEN; i++)
          {
            DBG_LOG(CAN_CTRL_MODULE, "[%d]: %x", i, data_hndl.msg_data[i])
          }
          
          #endif
          //test end

        }
        else  // Processing data if data record exist
        {
          switch (can_slot_setting[i].collection_type)
          {
          case CAN_CTRL_COLLECT_BY_CHANGE:
            bit_count = (data_hndl.stop_bit - data_hndl.start_bit) + 1;
            create_msg_for_hndl_data(can_rx_data.msg_data, comparing_msg, data_hndl.start_bit, bit_count);
            if( 0 != memcmp(&data_hndl.msg_data, &comparing_msg, sizeof(data_hndl.msg_data))) 
            {
              memset(&data_hndl.msg_data, 0 , sizeof(data_hndl.msg_data));
              create_hndl_data(can_rx_data, can_slot_setting[i], &data_hndl);
              status = set_can_hndl_data_to_slot(i, data_hndl);
              //test
              #ifdef CAN_CTRL_LOG_ENABLE
              DBG_LOG(CAN_CTRL_MODULE, "Receive data by change: ID: %x", can_rx_data.msg_id);
                for (size_t i = 0; i < CAN_MAX_DATA_LEN; i++)
                {
                  DBG_LOG(CAN_CTRL_MODULE, "[%d]: %x", i, can_rx_data.msg_data[i])
                }
                
              DBG_LOG(CAN_CTRL_MODULE, "Set data to slot by change: ID: %x", data_hndl.msg_id);
                for (size_t i = 0; i < CAN_MAX_DATA_LEN; i++)
                {
                  DBG_LOG(CAN_CTRL_MODULE, "[%d]: %x", i, data_hndl.msg_data[i])
                }
              #endif
              //end test
            }else
            {
              status = RV_FAILURE;
            }
            break;

          case CAN_CTRL_COLLECT_BY_TIME:
            //check previous messages time
            if (((can_rx_data.epoch_time - data_hndl.epoch_time) * 1000) >=  can_slot_setting[i].frequency_ms) // TOTO: remove convert seconds to millisecomds
            {
              memset(&data_hndl.msg_data, 0 , sizeof(data_hndl.msg_data));
              create_hndl_data(can_rx_data, can_slot_setting[i], &data_hndl);
              status = set_can_hndl_data_to_slot(i, data_hndl); 
              //test
              #ifdef CAN_CTRL_LOG_ENABLE
              DBG_LOG(CAN_CTRL_MODULE, "Receive data by time: ID: %x", can_rx_data.msg_id);
              for (size_t i = 0; i < CAN_MAX_DATA_LEN; i++)
              {
                DBG_LOG(CAN_CTRL_MODULE, "[%d]: %x", i, can_rx_data.msg_data[i])
              }
              DBG_LOG(CAN_CTRL_MODULE, "Set data to slot by time: ID: %x", data_hndl.msg_id);
              for (size_t i = 0; i < CAN_MAX_DATA_LEN; i++)
              {
                DBG_LOG(CAN_CTRL_MODULE, "[%d]: %x", i, data_hndl.msg_data[i])
              }
              #endif
              //end test
            }else
            {
              status = RV_FAILURE;
            }
            break;
          default:
            status = RV_FAILURE;
            break;
          }
          memset(comparing_msg, 0, sizeof(comparing_msg));
        }
        
        if (RV_SUCCESS == status)
        {
          set_hndl_data_to_datarecord(data_hndl, i);
        }
        memset(&data_hndl, 0 , sizeof(can_data_hndl_t));
      }
    }
  }
  return status;
}

static RV_t set_hndl_data_to_datarecord(can_data_hndl_t hndl_data, uint16_t setting_idx)
{
  RV_t status = RV_FAILURE;
  data_record_t datarecord = {0};

  datarecord.record_type = DATA_REC_RD_TYPE_CAN;
  datarecord.timestamp = hndl_data.epoch_time;
  datarecord.payload.can.can_id = hndl_data.can_id;
  datarecord.payload.can.msg_id = hndl_data.msg_id;
  sdrammemcpy(&datarecord.payload.can.data, &hndl_data.msg_data, sizeof(hndl_data.msg_data)); 
  datarecord.payload.can.slot_id = setting_idx;
  status = set_msg_to_queue(get_data_record_queue_hndlr(), &datarecord, CAN_CTRL_QUEUE_MSG_PRIOR, CAN_CTRL_QUEUE_MSG_TIMEOUT);

  return status;
}

static RV_t set_can_hndl_data_to_slot(uint16_t slot_number, can_data_hndl_t hndl_data)
{
  RV_t status = RV_FAILURE;
  sdrammemcpy(&can_slot_handle[slot_number], &hndl_data, sizeof(can_data_hndl_t));
  status = RV_SUCCESS;
  return status;
}

static RV_t get_can_hndl_data_from_slot(uint16_t slot_number, can_data_hndl_t *hndl_data)
{
  RV_t status = RV_FAILURE;

  assert_param(hndl_data);

  if (CAN_CTRL_SLOT_INIT == can_slot_handle[slot_number].is_init)
  {
    sdrammemcpy(hndl_data, &can_slot_handle[slot_number], sizeof(can_data_hndl_t));
    status = RV_SUCCESS;
  }
  return status;
}

void create_msg_for_hndl_data(uint8_t *input_array, uint8_t *output_array, int start_bit, int bit_range) 
{
  for (int i = 0; i < 64; i++) 
  {
    int input_index = i / 8;
    int input_bit = i % 8;
    int output_index = i / 8;
    int output_bit = i % 8;
    if ((input_array[input_index] >> input_bit) & 1) 
    {
      if (i >= start_bit && i < start_bit + bit_range) 
      {
          output_array[output_index] |= (1 << output_bit);
      } 
      else 
      {
          output_array[output_index] &= ~(1 << output_bit);
      }
    } 
    else 
    {
      output_array[output_index] &= ~(1 << output_bit);
    }
  }
}

static void create_hndl_data(can_data_t can_data, can_slot_settings_t can_slot_setting, can_data_hndl_t *hndl_data)
{
  assert_param(hndl_data);

  hndl_data->can_id = can_data.can_id;
  hndl_data->msg_id = can_data.msg_id;
  hndl_data->start_bit = can_slot_setting.start_bit;
  hndl_data->stop_bit = can_slot_setting.stop_bit;
  uint8_t bit_lenght = (hndl_data->stop_bit - hndl_data->start_bit) + 1;
  create_msg_for_hndl_data(can_data.msg_data, hndl_data->msg_data, can_slot_setting.start_bit, bit_lenght);
  hndl_data->epoch_time = can_data.epoch_time;
  hndl_data->datetime = can_data.datetime;

}


static bool can_slot_setting_validator(can_slot_settings_t settings)
{ 
  RV_t status = RV_SUCCESS;

  if((settings.can_id <= CAN_UNDEF) || (settings.can_id >= CAN_MAX_VAL))
  {
    status |= RV_FAILURE;
  }

  switch (settings.can_id)
  {
  case CAN_1:
    // TODO: add fiter to OTW adress
    if ((settings.msg_id > CAN_1_ID_END) || (settings.msg_id < CAN_1_ID_START) || (RV_SUCCESS == otwc_check_responce_id(settings.msg_id)))
    {
      status |= RV_FAILURE;
    }
    break;

  case CAN_2:
    // TODO: add fiter to OTW adress
    if ((settings.msg_id > CAN_2_ID_END) || (settings.msg_id < CAN_2_ID_START) || (RV_SUCCESS == otwc_check_responce_id(settings.msg_id)))
    {
      status |= RV_FAILURE;
    }
    break;  
  default:
    status |= RV_FAILURE;
    break;
  }

  if (settings.start_bit > CAN_CTRL_MAX_DATA_BIT - 1)
  {
    status |= RV_FAILURE;
  }
  
  if (settings.stop_bit > CAN_CTRL_MAX_DATA_BIT - 1)
  {
    status |= RV_FAILURE;
  }
  
  if (settings.start_bit > settings.stop_bit)
  {
    status |= RV_FAILURE;
  }

  if (settings.collection_type >= CAN_CTRL_COLLECT_TYPE_COUNT)
  {
    status |= RV_FAILURE;
  }

  if (settings.dr_id > CAN_CTRL_SLOT_LENGH)
  {
    status |= RV_FAILURE;
  }

if (CAN_CTRL_COLLECT_BY_TIME == settings.collection_type)
{
  if ((settings.frequency_ms < CAN_CTRL_MIN_COLLECT_TIME_MS) || (settings.frequency_ms > CAN_CTRL_MAX_COLLECT_TIME_MS))
  {
    status |= RV_FAILURE;
  }
}
  return status;
}

static int32_t get_empty_setting_slot(void)
{
  int32_t slot_number = -1;

  for (size_t i = 0; i < CAN_CTRL_SLOT_LENGH; i++)
  {
    if (CAN_CTRL_SLOT_INIT != can_slot_setting[i].is_init)
    {
      slot_number = i;
      break;
    }
  }

  return slot_number;
}

static uint16_t get_can_setting_free_space(void)
{
  uint16_t free_space = 0;

  for (size_t i = 0; i < CAN_CTRL_SLOT_LENGH; i++)
  {
    if (CAN_CTRL_SLOT_INIT != can_slot_setting[i].is_init)
    {
      free_space ++;
    }
  }
  return free_space;
}

RV_t can_ctrl_set_settings_to_slot(can_slot_settings_t datasettings)
{
  RV_t status = RV_FAILURE;
  int32_t empty_slot = -1;

  if (RV_SUCCESS == can_slot_setting_validator(datasettings))
  {
    //empty_slot = get_empty_setting_slot();
    // if (0 <= empty_slot)
    // {
      sdrammemcpy(&can_slot_setting[(uint16_t)datasettings.dr_id], &datasettings, sizeof(can_slot_settings_t));
      can_slot_setting[(uint16_t)datasettings.dr_id].is_init = CAN_CTRL_SLOT_INIT;
      status = flash_set_can_filter(can_slot_setting);
    //}
  }

  return status;
}

RV_t can_ctrl_set_settings_to_slot_for_number(uint16_t slot_number, can_slot_settings_t datasettings)
{
  RV_t status = RV_FAILURE;
  int32_t empty_slot = -1;

  if (slot_number < CAN_CTRL_SLOT_LENGH)
  {  
    if (RV_SUCCESS == can_slot_setting_validator(datasettings))
    {
        sdrammemcpy(&can_slot_setting[slot_number], &datasettings, sizeof(can_slot_settings_t));
        can_slot_setting[slot_number].is_init = CAN_CTRL_SLOT_INIT;
        status = RV_SUCCESS;
        flash_set_can_filter(can_slot_setting);
    }
  }

  return status;
}


RV_t can_ctrl_delete_settings_from_slot(uint16_t slot_number)
{
  RV_t status = RV_FAILURE;
  can_slot_settings_t can_slot_settings_def = CAN_CTRL_SLOT_SETTINGS_INIT;
  can_data_hndl_t can_slot_handle_def = CAN_CTRL_HANDLE_DATA_INIT;

  if (slot_number < CAN_CTRL_SLOT_LENGH)
  {
    // uint16_t i = slot_number;
    // delete data from can_slot_setting array
    // for (; i < CAN_CTRL_SLOT_LENGH; i++)
    // {
    //   if(CAN_CTRL_SLOT_INIT == can_slot_setting[i+1].is_init)
    //   {
    //     sdrammemcpy(&can_slot_setting[i], &can_slot_setting[i+1], sizeof(can_slot_settings_t));
    //   }else
    //   {
    //     sdrammemcpy(&can_slot_setting[i], &can_slot_settings_def, sizeof(can_slot_settings_t));
    //     break;
    //   }
    // }
    sdrammemcpy(&can_slot_setting[slot_number], &can_slot_settings_def, sizeof(can_slot_settings_t));
    flash_set_can_filter(can_slot_setting);

    // delete data from can_slot_handle array
    // i = slot_number;
    // for (; i < CAN_CTRL_SLOT_LENGH; i++)
    // {
    //   if(CAN_CTRL_SLOT_INIT == can_slot_handle[i+1].is_init)
    //   {
    //     sdrammemcpy(&can_slot_handle[i], &can_slot_handle[i+1], sizeof(can_data_hndl_t));
    //   }else
    //   {
    //     sdrammemcpy(&can_slot_handle[i], &can_slot_handle_def, sizeof(can_data_hndl_t));
    //     break;
    //   }
    // }
    status = RV_SUCCESS;
  }
  return status;
}

RV_t can_ctrl_delete_all_settings_from_slots(void)
{
  RV_t status = RV_FAILURE;
  can_slot_settings_t can_slot_settings_def = CAN_CTRL_SLOT_SETTINGS_INIT;

  for (size_t i = 0; i < CAN_CTRL_SLOT_LENGH; i++)
  {
    sdrammemcpy(&can_slot_setting[i], &can_slot_settings_def, sizeof(can_slot_settings_t));
  }
  status = RV_SUCCESS;
  flash_set_can_filter(can_slot_setting);

  return status;
}

RV_t can_ctrl_init(void)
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

    CanTxTaskHandle = osThreadNew(canTxTaskHndlr, NULL, &canTxTask_attributes);
    CanRxTaskHandle = osThreadNew(canRxTaskHndlr, NULL, &canRxTask_attributes);

    if ((CanTxTaskHandle == NULL)
        && (CanRxTaskHandle == NULL))
    {
      status = RV_FAILURE;
    }
  } while (0);

  #ifdef CAN_CTRL_LOG_ENABLE
  DBG_LOG(CAN_CTRL_MODULE, "CAN Control init completed");
  #endif

  return status;
}

RV_t can_ctrl_deinit(void)
{
  RV_t status = RV_FAILURE;
  static bool is_deinit = false;
  can_slot_settings_t can_slot_settings_def = CAN_CTRL_SLOT_SETTINGS_INIT;

  do
  {
    if (is_deinit)
    {
      break;
    }
    
    is_deinit = true;
    
    for (size_t i = 0; i < CAN_CTRL_SLOT_LENGH; i++)
    {
      sdrammemcpy(&can_slot_setting[i], &can_slot_settings_def, sizeof(can_slot_settings_t));
    }
    
    vTaskDelete(CanTxTaskHandle);
    vTaskDelete(CanRxTaskHandle);
  } while (0);
   
  return status;
}

RV_t can_ctrl_get_settings_from_slot(uint16_t slot_number, can_slot_settings_t *datasettings)
{
  RV_t status = RV_FAILURE;

  if (CAN_CTRL_SLOT_INIT == can_slot_setting[slot_number].is_init)
  {
    sdrammemcpy(datasettings, &can_slot_setting[slot_number], sizeof(can_slot_settings_t));
    status = RV_SUCCESS;
  }
  return status;
}

static RV_t flash_set_can_filter(can_slot_settings_t *can_filter_settings)
{
  RV_t status = RV_FAILURE;
  qspi_data_t data = {0};

  uint16_t size = 0;
  size = sizeof(can_slot_settings_t) * CAN_CTRL_SLOT_LENGH;
  
  data.len = sizeof(can_slot_settings_t) * CAN_CTRL_SLOT_LENGH;
  data.data = (uint8_t*)can_filter_settings;
  data.address = FLASH_ADDR_CAN_FILTER;
  status = qspi_mngr_set_data(&data);

  return status;
}

static RV_t flash_get_can_filter(can_slot_settings_t *can_filter_settings)
{
  RV_t status = RV_FAILURE;

  uint16_t size = 0;
  size =  sizeof(can_slot_settings_t) * CAN_CTRL_SLOT_LENGH;

  status = qspi_mngr_get_data((uint8_t*)can_filter_settings, FLASH_ADDR_CAN_FILTER, (sizeof(can_slot_settings_t) * CAN_CTRL_SLOT_LENGH));

  return status;
}
