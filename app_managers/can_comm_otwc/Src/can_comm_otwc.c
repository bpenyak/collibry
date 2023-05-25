#include "string.h"
#include "can_comm_otwc.h"


static otwc_handle_t otwc_handle = OTWC_HNDL_INIT;

static otwc_record_cfg_descr_t otwc_config[OTWC_CFG_LENGHT] = {OTWC_CFG_INIT};

can_comm_otwc_cb externall_calback;

void cann_comm_otwc_cb(void *p_context)
{
   otwc_handle_t *state = p_context;
   //:TODO handling otwc data

  #ifdef OTWC_LOGS_ENABLE
   DBG_LOG("","OTWC Responce ID: %x, Responce data: %x %x %x %x %x %x %x %x", state->responce_data.msg_id, 
            state->responce_data.msg_data[0], 
            state->responce_data.msg_data[1],
            state->responce_data.msg_data[2],
            state->responce_data.msg_data[3],
            state->responce_data.msg_data[4],
            state->responce_data.msg_data[5],
            state->responce_data.msg_data[6],
            state->responce_data.msg_data[7]
            );
  #endif

}

static RV_t otwc_slot_setting_validator(otwc_record_cfg_descr_t settings)
{
  RV_t status = RV_SUCCESS;

  if((settings.request_descr.can_id <= CAN_UNDEF) || (settings.request_descr.can_id  >= CAN_MAX_VAL))
  {
    status |= RV_FAILURE;
  }

  if (settings.request_descr.msg_len > CAN_MAX_DATA_LEN)
  {
    status |= RV_FAILURE;
  }

  return status;
} 

static int32_t otwc_get_empty_setting_slot(void)
{
  int32_t slot_number = -1;

  for (size_t i = 0; i < OTWC_CFG_LENGHT; i++)
  {
    if (!otwc_config[i].is_init)
    {
      slot_number = i;
      break;
    }
  }

  return slot_number;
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
    otwc_handle.otwc_status = OTWC_RESPONCE_ALLOW;
    get_datetime(&datetime);
    otwc_handle.responce_data.epoch_time = (RTC_ToEpoch(&datetime.time, &datetime.date) * 1000);
    status = RV_SUCCESS;

    #ifdef OTWC_LOGS_ENABLE
    DBG_LOG("","OTWC Request ID: %x, Request data: %x %x %x %x %x %x %x %x", otwc_handle.config_data->request_descr.msg_id, 
    otwc_handle.config_data->request_descr.msg_data[0], 
    otwc_handle.config_data->request_descr.msg_data[1],
    otwc_handle.config_data->request_descr.msg_data[2],
    otwc_handle.config_data->request_descr.msg_data[3],
    otwc_handle.config_data->request_descr.msg_data[4],
    otwc_handle.config_data->request_descr.msg_data[5],
    otwc_handle.config_data->request_descr.msg_data[6],
    otwc_handle.config_data->request_descr.msg_data[7]);
    #endif

    if (!otwc_handle.config_data->check_responce)
    {
      externall_calback(&otwc_handle);
    }
  }
 }

 return status;
}

static RV_t otwc_responce_hndlr(can_data_t responce_data)
{
  RV_t status = RV_FAILURE; 

  if (OTWC_RESPONCE_ALLOW == otwc_handle.otwc_status)
  {
    if (otwc_handle.config_data->check_responce)
    {
      if (responce_data.msg_id == otwc_handle.config_data->responce_id)
      {
        memcpy(&otwc_handle.responce_data, &responce_data, sizeof(can_data_t));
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
  uint32_t epoch_time = 0;  

  get_datetime(&datetime);
  epoch_time = (RTC_ToEpoch(&datetime.time, &datetime.date) * 1000);

  uint32_t test_time = epoch_time - otwc_handle.responce_data.epoch_time;
  if ((OTWC_RESPONCE_ALLOW == otwc_handle.otwc_status)
      && (OTWC_WAIT_TIME_MS < ((epoch_time - otwc_handle.responce_data.epoch_time))))
  {
    otwc_handle.otwc_status = OTWC_NO_OPERATIONS;
    externall_calback(&otwc_handle);
  }

}

void otwc_comm_handler(can_data_t data)
{
  otwc_request_hndlr();
  otwc_responce_hndlr(data);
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

    // for test

    otwc_record_cfg_descr_t settings_get = OTWC_CFG_INIT;
    settings_get.request_descr.can_id = CAN_1;
    settings_get.request_descr.msg_id = 0x7E0;
    settings_get.request_descr.msg_data[0] = 0x03;
    settings_get.request_descr.msg_data[1] = 0x14;
    settings_get.request_descr.msg_data[2] = 0x71;
    settings_get.request_descr.msg_data[3] = 0xAA;
    settings_get.request_descr.msg_data[4] = 0x00;
    settings_get.request_descr.msg_data[5] = 0x00;
    settings_get.request_descr.msg_data[6] = 0x00;
    settings_get.request_descr.msg_data[7] = 0x00;
    settings_get.request_descr.msg_len = 8;
    settings_get.responce_id = 0x7E8;
    settings_get.check_responce = true;

    otwc_record_cfg_descr_t settings_set = OTWC_CFG_INIT;
    settings_set.request_descr.can_id = CAN_1;
    settings_set.request_descr.msg_id = 0x7E0;
    settings_set.request_descr.msg_data[0] = 0x07;
    settings_set.request_descr.msg_data[1] = 0x14;
    settings_set.request_descr.msg_data[2] = 0x71;
    settings_set.request_descr.msg_data[3] = 0xAA;
    settings_set.request_descr.msg_data[4] = 0xBB;
    settings_set.request_descr.msg_data[5] = 0x12;
    settings_set.request_descr.msg_data[6] = 0x34;
    settings_set.request_descr.msg_data[7] = 0x56;
    settings_set.request_descr.msg_len = 8;
    settings_set.responce_id = 0x7E8;
    settings_set.check_responce = false;

    otwc_set_settings_to_slot(settings_get);
    otwc_set_settings_to_slot(settings_set);
    // test end
  } while (0);

  #ifdef OTWC_LOGS_ENABLE
  DBG_LOG("","can_OTWC_init");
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
  DBG_LOG("","can_OTWC_deinit");
  #endif

  return status;
}

RV_t otwc_get_settings_from_slot(uint16_t setting_idx, otwc_record_cfg_descr_t *otwc_settings)
{
  RV_t status = RV_FAILURE;

  if (otwc_config[setting_idx].is_init)
  {
    memcpy(otwc_settings, &otwc_config[setting_idx], sizeof(otwc_record_cfg_descr_t));
    status = RV_SUCCESS;
  }

  return status;
}

RV_t otwc_check_responce_id(uint32_t msg_id)
{
  RV_t status = RV_FAILURE;

  for (size_t i = 0; i < OTWC_CFG_LENGHT; i++)
  {
    if(otwc_config[i].is_init)
    {
      if (msg_id == otwc_config[i].responce_id)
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

RV_t otwc_set_settings_to_slot(otwc_record_cfg_descr_t settings)
{
  RV_t status = RV_FAILURE;
  int32_t empty_slot = -1;

  if (RV_SUCCESS == otwc_slot_setting_validator(settings))
  {
    empty_slot = otwc_get_empty_setting_slot();
    if (0 <= empty_slot)
    {
      memcpy(&otwc_config[(uint16_t)empty_slot], &settings, sizeof(otwc_record_cfg_descr_t));
      otwc_config[(uint16_t)empty_slot].is_init = true;
      status = RV_SUCCESS;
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
    uint16_t i = slot_number;
    // delete data from can_slot_setting array
    for (; i < OTWC_CFG_LENGHT; i++)
    {
      if(otwc_config[i+1].is_init)
      {
        memcpy(&otwc_config[i], &otwc_config[i+1], sizeof(otwc_record_cfg_descr_t));
      }else
      {
        memcpy(&otwc_config[i], &otwc_cfg_def, sizeof(otwc_record_cfg_descr_t));
        break;
      }
    }
    status = RV_SUCCESS;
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
  status = RV_SUCCESS;
  // TODO: add delete settings in FLASH memory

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
      //OTWC_RESP_DATA_CLEAR(otwc_handle.responce_data);
      memset(&otwc_handle.responce_data, 0, sizeof(can_data_t));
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
