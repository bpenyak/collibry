#include "can_comm_otw.h"

#include "string.h"


static otw_handle_t otw_handle = OTW_HNDL_INIT;

static otw_record_cfg_descr_t otw_config[OTW_CFG_LENGHT] = {OTW_CFG_INIT};

can_comm_otw_cb externall_calback;

void cann_comm_otw_cb(void *p_context)
{
   otw_handle_t *state = p_context;
   //:TODO handling otw data

}

static RV_t otw_slot_setting_validator(otw_record_cfg_descr_t settings)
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

static int32_t otw_get_empty_setting_slot(void)
{
  int32_t slot_number = -1;

  for (size_t i = 0; i < OTW_CFG_LENGHT; i++)
  {
    if (!otw_config[i].is_init)
    {
      slot_number = i;
      break;
    }
  }

  return slot_number;
}

static RV_t otw_request_hndlr(void)
{
 RV_t status = RV_FAILURE;
 rtc_datetime_t datetime = {0};

 if (OTW_REQUEST_ALLOW == otw_handle.otw_status)
 {
  status = can_data_xmtr_send(otw_handle.config_data->request_descr);
  if (status == RV_SUCCESS) // Request transmited successful
  {
    otw_handle.otw_status = OTW_RESPONCE_ALLOW;
    get_datetime(&datetime);
    otw_handle.responce_data.epoch_time = (RTC_ToEpoch(&datetime.time, &datetime.date) * 1000);
    status = RV_SUCCESS;
    if (!otw_handle.config_data->check_responce)
    {
      externall_calback(&otw_handle);
    }
  }
 }

 return status;
}

static RV_t otw_responce_hndlr(can_data_t responce_data)
{
  RV_t status = RV_FAILURE; 

  if (OTW_RESPONCE_ALLOW == otw_handle.otw_status)
  {
    if (otw_handle.config_data->check_responce)
    {
      if (responce_data.msg_id == otw_handle.config_data->responce_id)
      {
        memcpy(&otw_handle.responce_data, &responce_data, sizeof(can_data_t));
        externall_calback(&otw_handle);
        otw_handle.otw_status = OTW_NO_OPERATIONS;
      }
    }
    else
    {
      otw_handle.otw_status = OTW_NO_OPERATIONS;
    }
  }
  
  return status;
}

static void otw_wait_data_hndlr(void)
{
  rtc_datetime_t datetime = {0};
  uint32_t epoch_time = 0;  

  get_datetime(&datetime);
  epoch_time = (RTC_ToEpoch(&datetime.time, &datetime.date) * 1000);

  uint32_t test_time = epoch_time - otw_handle.responce_data.epoch_time;
  if ((OTW_RESPONCE_ALLOW == otw_handle.otw_status)
      && (OTW_WAIT_TIME_MS < ((epoch_time - otw_handle.responce_data.epoch_time))))
  {
    otw_handle.otw_status = OTW_NO_OPERATIONS;
    externall_calback(&otw_handle);
  }

}

void otw_comm_handler(can_data_t data)
{
  otw_request_hndlr();
  otw_responce_hndlr(data);
  otw_wait_data_hndlr();
}


RV_t otw_init(can_comm_otw_cb callback)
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

    otw_record_cfg_descr_t settings_get = OTW_CFG_INIT;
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

    otw_record_cfg_descr_t settings_set = OTW_CFG_INIT;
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

    otw_set_settings_to_slot(settings_get);
    otw_set_settings_to_slot(settings_set);
    // test end
  } while (0);

  DBG_LOG("","can_OTW_init");
  return status;
}

RV_t otw_deinit(void)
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

  DBG_LOG("","can_OTW_deinit");
  return status;
}

RV_t otw_get_settings_from_slot(uint16_t setting_idx, otw_record_cfg_descr_t *otw_settings)
{
  RV_t status = RV_FAILURE;

  if (otw_config[setting_idx].is_init)
  {
    memcpy(otw_settings, &otw_config[setting_idx], sizeof(otw_record_cfg_descr_t));
    status = RV_SUCCESS;
  }

  return status;
}

RV_t otw_check_responce_id(uint32_t msg_id)
{
  RV_t status = RV_FAILURE;

  for (size_t i = 0; i < OTW_CFG_LENGHT; i++)
  {
    if(otw_config[i].is_init)
    {
      if (msg_id == otw_config[i].responce_id)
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

RV_t otw_set_settings_to_slot(otw_record_cfg_descr_t settings)
{
  RV_t status = RV_FAILURE;
  int32_t empty_slot = -1;

  if (RV_SUCCESS == otw_slot_setting_validator(settings))
  {
    empty_slot = otw_get_empty_setting_slot();
    if (0 <= empty_slot)
    {
      memcpy(&otw_config[(uint16_t)empty_slot], &settings, sizeof(otw_record_cfg_descr_t));
      otw_config[(uint16_t)empty_slot].is_init = true;
      status = RV_SUCCESS;
    }
  }

  return status;
}

RV_t otw_delete_settings_from_slot(uint16_t slot_number)
{
  RV_t status = RV_FAILURE;
  otw_record_cfg_descr_t otw_cfg_def = OTW_CFG_INIT;

  if (slot_number < OTW_CFG_LENGHT)
  {
    uint16_t i = slot_number;
    // delete data from can_slot_setting array
    for (; i < OTW_CFG_LENGHT; i++)
    {
      if(otw_config[i+1].is_init)
      {
        memcpy(&otw_config[i], &otw_config[i+1], sizeof(otw_record_cfg_descr_t));
      }else
      {
        memcpy(&otw_config[i], &otw_cfg_def, sizeof(otw_record_cfg_descr_t));
        break;
      }
    }
    status = RV_SUCCESS;
  }
  return status;
}

RV_t otw_delete_all_settings_from_slots(void)
{
  RV_t status = RV_FAILURE;
  otw_record_cfg_descr_t otw_cfg_def = OTW_CFG_INIT;

  for (size_t i = 0; i < OTW_CFG_LENGHT; i++)
  {
    memcpy(&otw_config[i], &otw_cfg_def, sizeof(otw_record_cfg_descr_t));
  }
  status = RV_SUCCESS;
  // TODO: add delete settings in FLASH memory

  return status;
}

can_number_t otw_get_can_bus(void)
{
  can_number_t can_id = CAN_UNDEF;

  if (CAN_UNDEF != otw_handle.config_data->request_descr.can_id)
  {
    can_id = otw_handle.config_data->request_descr.can_id;
  }
  
  return can_id;
}

RV_t otw_requested_data(uint8_t config_idx)
{
  RV_t status = RV_FAILURE;
  otw_record_cfg_descr_t otw_settings = OTW_CFG_INIT;

  do
  {
    if (config_idx > (OTW_CFG_LENGHT - 1))
    {
      break;
    }

    if (RV_SUCCESS != otw_get_settings_from_slot(config_idx, &otw_settings))
    {
      break;
    }
      
    if (OTW_NO_OPERATIONS == otw_handle.otw_status)
    {
      memcpy(otw_handle.config_data, &otw_settings, sizeof(otw_record_cfg_descr_t));
      //OTW_RESP_DATA_CLEAR(otw_handle.responce_data);
      memset(&otw_handle.responce_data, 0, sizeof(can_data_t));
      otw_handle.otw_record_idx = config_idx;
      otw_handle.otw_status = OTW_REQUEST_ALLOW;
      status = RV_SUCCESS;
    }
    else
    {
      break;
    }

  } while (0);
    
  return status;
}
