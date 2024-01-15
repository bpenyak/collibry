#include "string.h"
#include "can_comm_otwc.h"
#include "aws_data_mngr.h"

#define OTWC_MODULE     "OTWC"

static RV_t flash_set_otwc_setting(otwc_record_cfg_descr_t *otwc_settings);
static RV_t flash_get_otwc_setting(otwc_record_cfg_descr_t *otwc_settings);

static otwc_handle_t otwc_handle = OTWC_HNDL_INIT;

static otwc_record_cfg_descr_t otwc_config[OTWC_CFG_LENGHT] = {OTWC_CFG_INIT};
static uint8_t otwc_response_buffer[OTWC_RESPONSE_BUFFER_LEN] = {'\0'};

can_comm_otwc_cb externall_calback;

void cann_comm_otwc_cb(void *p_context)
{
   otwc_handle_t *state = p_context;

  #ifdef OTWC_LOGS_ENABLE
      DBG_LOG(OTWC_MODULE, "OTWC Response ID: %x, Response data:", state->response_data.msg_id);
      for (size_t i = 0; i <state->response_data.msg_len; i++)
      {
        DBG_LOG(OTWC_MODULE, "[%d]: %x", i, state->response_data.msg_data[i])
      }
  #endif

  uint16_t len = 0;
  uint16_t device_id = 0;
  get_device_id(&device_id);

  memset(otwc_response_buffer, '\0', sizeof(otwc_response_buffer));
  sprintf(otwc_response_buffer, OTWC_DATA_COMMAND_GET_START_STR, device_id, state->config_data->slot_id);

  len = strlen(otwc_response_buffer);
  snprintf(otwc_response_buffer + len, OTWC_RESPONSE_BUFFER_LEN - len, "%X", state->response_data.msg_id);

  if (0 == state->response_data.msg_len)
  {
    len = strlen(otwc_response_buffer);
    snprintf(otwc_response_buffer + len, OTWC_RESPONSE_BUFFER_LEN - len, ",%s", ";");
  }
  else
  {
    for (size_t i = 0; i < state->response_data.msg_len; i++)
    {
      len = strlen(otwc_response_buffer);
      snprintf(otwc_response_buffer + len, OTWC_RESPONSE_BUFFER_LEN - len, ",%X", state->response_data.msg_data[i]);
    }
    snprintf(otwc_response_buffer + len, OTWC_RESPONSE_BUFFER_LEN - len, "%s", ";");
  }
  

  len = strlen(otwc_response_buffer);
  snprintf(otwc_response_buffer + len, OTWC_RESPONSE_BUFFER_LEN - len, "%s", OTWC_DATA_COMMAND_GET_END_STR);

  aws_response_data_to_otwc_topic(otwc_response_buffer);
}

static RV_t otwc_slot_setting_validator(otwc_record_cfg_descr_t settings)
{
  RV_t status = RV_SUCCESS;

  switch (settings.request_descr.can_id)
  {
  case CAN_1:
    if ((settings.request_descr.msg_id > CAN_1_ID_END) || (settings.request_descr.msg_id < CAN_1_ID_START))
    {
      status |= RV_FAILURE;
    }
    break;

  case CAN_2:
    if ((settings.request_descr.msg_id > CAN_2_ID_END) || (settings.request_descr.msg_id < CAN_2_ID_START))
    {
      status |= RV_FAILURE;
    }
    break;  
  default:
    status |= RV_FAILURE;
    break;
  }

  if((settings.request_descr.can_id <= CAN_UNDEF) || (settings.request_descr.can_id  >= CAN_MAX_VAL))
  {
    status |= RV_FAILURE;
  }

  if (settings.request_descr.msg_len > CAN_MAX_DATA_LEN)
  {
    status |= RV_FAILURE;
  }

  if (settings.slot_id >= OTWC_CFG_LENGHT)
  {
    status |= RV_FAILURE;
  }

  if ((settings.response_id > CAN_2_ID_END) || (settings.response_id < CAN_2_ID_START))
  {
    status |= RV_FAILURE;
  }
   
  return status;
} 


static RV_t otwc_request_hndlr(void)
{
 RV_t status = RV_FAILURE;
 rtc_datetime_t datetime = {0};

 if (OTWC_REQUEST_ALLOW == otwc_handle.otwc_status)
 {
  status = can_data_xmtr_send(otwc_handle.config_data->request_descr);
  if (status == RV_SUCCESS) // Request transmited successful
  {
    otwc_handle.otwc_status = OTWC_RESPONSE_ALLOW;
    get_datetime(&datetime);
    otwc_handle.response_data.epoch_time = (RTC_ToEpoch(&datetime.time, &datetime.date) * 1000);
    status = RV_SUCCESS;

    #ifdef OTWC_LOGS_ENABLE
      DBG_LOG(OTWC_MODULE, "OTWC Request ID: %x, Request data:", (unsigned int)otwc_handle.config_data->request_descr.msg_id);
      for (size_t i = 0; i < otwc_handle.config_data->request_descr.msg_len; i++)
      {
        DBG_LOG(OTWC_MODULE, "[%d]: %x", i, otwc_handle.config_data->request_descr.msg_data[i])
      }
    #endif

    if (!otwc_handle.config_data->check_response)
    {
      externall_calback(&otwc_handle);
    }
  }
 }

 return status;
}

static RV_t otwc_response_hndlr(can_data_t response_data)
{
  RV_t status = RV_FAILURE; 

  if (OTWC_RESPONSE_ALLOW == otwc_handle.otwc_status)
  {
    if (otwc_handle.config_data->check_response)
    {
      if (response_data.msg_id == otwc_handle.config_data->response_id)
      {
        memcpy(&otwc_handle.response_data, &response_data, sizeof(can_data_t));
        externall_calback(&otwc_handle);
        otwc_handle.otwc_status = OTWC_NO_OPERATIONS;
      }
    }
    else
    {
      otwc_handle.otwc_status = OTWC_NO_OPERATIONS;
    }
  }
  
  return status;
}

static void otwc_wait_data_hndlr(void)
{
  rtc_datetime_t datetime = {0};
  uint64_t epoch_time = 0;  

  get_datetime(&datetime);
  epoch_time = (RTC_ToEpoch(&datetime.time, &datetime.date) * 1000);

  uint32_t test_time = epoch_time - otwc_handle.response_data.epoch_time;
  if ((OTWC_RESPONSE_ALLOW == otwc_handle.otwc_status)
      && (OTWC_WAIT_TIME_MS < ((epoch_time - otwc_handle.response_data.epoch_time))))
  {
    otwc_handle.otwc_status = OTWC_NO_OPERATIONS;
    externall_calback(&otwc_handle);
  }

}

static RV_t flash_set_otwc_setting(otwc_record_cfg_descr_t *otwc_settings)
{
  RV_t status = RV_FAILURE;
  qspi_data_t data = {0};

  uint16_t size = 0;
  size = sizeof(otwc_record_cfg_descr_t) * OTWC_CFG_LENGHT;
  
  data.len = sizeof(otwc_record_cfg_descr_t) * OTWC_CFG_LENGHT;
  data.data = (uint8_t*)otwc_settings;
  data.address = FLASH_ADDR_OTWC_SETTINGS;
  status = qspi_mngr_set_data(&data);

  return status;
}

static RV_t flash_get_otwc_setting(otwc_record_cfg_descr_t *otwc_settings)
{
  RV_t status = RV_FAILURE;

  uint16_t size = 0;
  size =  sizeof(otwc_record_cfg_descr_t) * OTWC_CFG_LENGHT;

  status = qspi_mngr_get_data((uint8_t*)otwc_settings, FLASH_ADDR_OTWC_SETTINGS, (sizeof(otwc_record_cfg_descr_t) * OTWC_CFG_LENGHT));

  return status;
}

void otwc_comm_handler(can_data_t data)
{
  otwc_request_hndlr();
  otwc_response_hndlr(data);
  otwc_wait_data_hndlr();
}


RV_t otwc_init(can_comm_otwc_cb callback)
{
  RV_t status = RV_FAILURE;
  static bool is_init = false;

  do
  {
    if (is_init)
    {
      break;
    }
    
    if (NULL == callback)
    {
    	status = RV_NULLPTR;
      break;
    }

    is_init = true;
    externall_calback = callback;
    status = RV_SUCCESS;
    // otwc_record_cfg_descr_t settings_get = OTWC_CFG_INIT;
    // settings_get.request_descr.can_id = CAN_1;
    // settings_get.request_descr.msg_id = 0x7E0;
    // settings_get.request_descr.msg_data[0] = 0x03;
    // settings_get.request_descr.msg_data[1] = 0x14;
    // settings_get.request_descr.msg_data[2] = 0x71;
    // settings_get.request_descr.msg_data[3] = 0xAA;
    // settings_get.request_descr.msg_data[4] = 0x00;
    // settings_get.request_descr.msg_data[5] = 0x00;
    // settings_get.request_descr.msg_data[6] = 0x00;
    // settings_get.request_descr.msg_data[7] = 0x00;
    // settings_get.request_descr.msg_len = 8;
    // settings_get.response_id = 0x7E8;
    // settings_get.check_response = true;
     // settings_set.slot_id = 0;

    // otwc_record_cfg_descr_t settings_set = OTWC_CFG_INIT;
    // settings_set.request_descr.can_id = CAN_1;
    // settings_set.request_descr.msg_id = 0x7E0;
    // settings_set.request_descr.msg_data[0] = 0x07;
    // settings_set.request_descr.msg_data[1] = 0x14;
    // settings_set.request_descr.msg_data[2] = 0x71;
    // settings_set.request_descr.msg_data[3] = 0xAA;
    // settings_set.request_descr.msg_data[4] = 0xBB;
    // settings_set.request_descr.msg_data[5] = 0x12;
    // settings_set.request_descr.msg_data[6] = 0x34;
    // settings_set.request_descr.msg_data[7] = 0x56;
    // settings_set.request_descr.msg_len = 8;
    // settings_set.response_id = 0x7E8;
    // settings_set.check_response = false;
    // settings_set.slot_id = 1;

    //flash_get_otwc_setting(otwc_config);
  } while (0);

  #ifdef OTWC_LOGS_ENABLE
  DBG_LOG(OTWC_MODULE, "CAN OTWC init completed");
  #endif

  return status;
}

RV_t otwc_deinit(void)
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
    externall_calback = NULL;
    status = RV_SUCCESS;

  } while (0);

  #ifdef OTWC_LOGS_ENABLE
  DBG_LOG(OTWC_MODULE, "CAN OTWC deinit completed");
  #endif

  return status;
}

RV_t otwc_get_settings_from_slot(uint16_t setting_idx, otwc_record_cfg_descr_t *otwc_settings)
{
  RV_t status = RV_FAILURE;

  if (setting_idx < OTWC_CFG_LENGHT)
  {
    if (OTWC_SLOT_INIT == otwc_config[setting_idx].is_init)
    {
      memcpy(otwc_settings, &otwc_config[setting_idx], sizeof(otwc_record_cfg_descr_t));
      status = RV_SUCCESS;
    }
  }

  return status;
}

RV_t otwc_check_response_id(uint32_t msg_id)
{
  RV_t status = RV_FAILURE;

  for (size_t i = 0; i < OTWC_CFG_LENGHT; i++)
  {
    if(OTWC_SLOT_INIT == otwc_config[i].is_init)
    {
      if (msg_id == otwc_config[i].response_id)
      {
        status = RV_SUCCESS;
        break;
      }
    }
    else
    {
      break;
    }
  }

  return status;
}

RV_t otwc_set_settings_to_slot_for_number(uint16_t slot_number, otwc_record_cfg_descr_t settings)
{
  RV_t status = RV_FAILURE;

  if (slot_number < OTWC_CFG_LENGHT)
  { 
    if (RV_SUCCESS == otwc_slot_setting_validator(settings))
    {
      memcpy(&otwc_config[slot_number], &settings, sizeof(otwc_record_cfg_descr_t));
      otwc_config[slot_number].is_init = OTWC_SLOT_INIT;
      status = RV_SUCCESS;
      flash_set_otwc_setting(otwc_config);
    }
  }

  return status;
}


RV_t otwc_delete_settings_from_slot(uint16_t slot_number)
{
  RV_t status = RV_FAILURE;
  otwc_record_cfg_descr_t otwc_cfg_def = OTWC_CFG_INIT;

  if (slot_number < OTWC_CFG_LENGHT)
  {
    memcpy(&otwc_config[slot_number], &otwc_cfg_def, sizeof(otwc_record_cfg_descr_t)); 
    status = flash_set_otwc_setting(otwc_config); 
  }
  return status;
}

RV_t otwc_delete_all_settings_from_slots(void)
{
  RV_t status = RV_FAILURE;
  otwc_record_cfg_descr_t otwc_cfg_def = OTWC_CFG_INIT;

  for (size_t i = 0; i < OTWC_CFG_LENGHT; i++)
  {
    memcpy(&otwc_config[i], &otwc_cfg_def, sizeof(otwc_record_cfg_descr_t));
  }

  status = flash_set_otwc_setting(otwc_config);

  return status;
}

can_number_t otwc_get_can_bus(void)
{
  can_number_t can_id = CAN_UNDEF;

  if (CAN_UNDEF != otwc_handle.config_data->request_descr.can_id)
  {
    can_id = otwc_handle.config_data->request_descr.can_id;
  }
  
  return can_id;
}

RV_t otwc_requested_data(uint8_t config_idx)
{
  RV_t status = RV_FAILURE;
  otwc_record_cfg_descr_t otwc_settings = OTWC_CFG_INIT;

  do
  {
    if (config_idx > (OTWC_CFG_LENGHT - 1))
    {
      break;
    }

    if (RV_SUCCESS != otwc_get_settings_from_slot(config_idx, &otwc_settings))
    {
      break;
    }
      
    if (OTWC_NO_OPERATIONS == otwc_handle.otwc_status)
    {
      memcpy(otwc_handle.config_data, &otwc_settings, sizeof(otwc_record_cfg_descr_t));
      //OTWC_RESP_DATA_CLEAR(otwc_handle.response_data);
      memset(&otwc_handle.response_data, 0, sizeof(can_data_t));
      otwc_handle.otwc_record_idx = config_idx;
      otwc_handle.otwc_status = OTWC_REQUEST_ALLOW;
      status = RV_SUCCESS;
    }
    else
    {
      break;
    }

  } while (0);
    
  return status;
}

RV_t otwc_init_flash_data(void)
{
  RV_t status = RV_FAILURE;
  status = flash_get_otwc_setting(otwc_config);
  return status;
}

