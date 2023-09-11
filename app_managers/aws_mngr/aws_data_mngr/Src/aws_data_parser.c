#include "aws_data_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

RV_t cmd_parse_data_record(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.DR10=1,5F6,0,A,0,5;
  //GET.DR10;

  RV_t status = RV_FAILURE;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[10] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      // find index of start slot ID
      // start_pos = aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD);
      // end_pos = strstr(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      // end_pos += strlen(aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      //fill temp data array IDs data
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
      }
      cmd_storage->command_data.can_slot_setting.dr_id = atoi(data_str);

      break;

    case AWS_COMMAND_TYPE_SET:
      // find index of start slot ID
      // start_pos = aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD);
      // end_pos = strstr(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      // end_pos += strlen(aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      // data_idx = (end_pos - start_pos) + 1;
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      //fill temp data array IDs data
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
      }
      //find index of start data
      //set slot_id data
      cmd_storage->command_data.can_slot_setting.dr_id = atoi(data_str);
      data_idx++;
      //set can_id data
      i = 0;
      memset(data_str, 0, sizeof(data_str));
      for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
      }
      cmd_storage->command_data.can_slot_setting.can_id = atoi(data_str);
      data_idx++;
      // set msg ID data
      i = 0;
      memset(data_str, 0, sizeof(data_str));
      for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
      }
      cmd_storage->command_data.can_slot_setting.msg_id = strtol(data_str, NULL, 16);
      data_idx++;
      //set start bit
      i = 0;
      memset(data_str, 0, sizeof(data_str));
      for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
      }
      cmd_storage->command_data.can_slot_setting.start_bit = atoi(data_str);
      data_idx++;
      //set stop bit
      i = 0;
      memset(data_str, 0, sizeof(data_str));
      for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
      }
      cmd_storage->command_data.can_slot_setting.stop_bit = atoi(data_str);
      data_idx++;
      //set collection type
      i = 0;
      memset(data_str, 0, sizeof(data_str));
      for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
      }
      cmd_storage->command_data.can_slot_setting.collection_type = (can_ctrl_collection_type_t)atoi(data_str);
      data_idx++;
      //set frequency in ms
      i = 0;
      memset(data_str, 0, sizeof(data_str));
      for (; command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR; data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
      }
      cmd_storage->command_data.can_slot_setting.frequency_ms = (atoi(data_str)) * 1000;
      break;

    default:
      break;
  }

  status = RV_SUCCESS;

  return status;
}

RV_t cmd_parse_device_id(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.DID=4;
  //GET.DID;
  RV_t status = RV_FAILURE;
  uint8_t id_idx = 0;
  uint8_t num_str[10] = {0};

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR); id_idx++){}
      break;

    case AWS_COMMAND_TYPE_SET:
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR); id_idx++){}
      id_idx++;
      break;

    default:
      break;
  }
  
  for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
  {
    num_str[i] = command_string->command_data[id_idx];
    id_idx ++;
  }

  memcpy(cmd_storage->command_data.device_id, num_str, strlen(num_str));
  status = RV_SUCCESS;
  
  return status;
}

RV_t cmd_parse_can_bitrate(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.CAN1=500;
  //GET.CAN1;
  
  RV_t status = RV_FAILURE;
  can_number_t can_id = CAN_UNDEF;
  uint8_t num_str[10] = {0};

  uint8_t id_idx = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR); id_idx++){}
      id_idx--;
      cmd_storage->command_data.can_setting.can_id = (can_number_t)atoi(&command_string->command_data[id_idx]);
      id_idx++;
      break;

    case AWS_COMMAND_TYPE_SET:
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR); id_idx++){}
      id_idx--;
      cmd_storage->command_data.can_setting.can_id = (can_number_t)atoi(&command_string->command_data[id_idx]);
      id_idx +=2;
      break;

    default:
      break;
  }

  for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
  {
    num_str[i] = command_string->command_data[id_idx];
    id_idx ++;
  }  
  
  cmd_storage->command_data.can_setting.can_speed = atoi(num_str);

  status = RV_SUCCESS;
  return status;
}

RV_t cmd_parse_gps_freq(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.GPS=5;
  //GET.GPS;
  RV_t status = RV_FAILURE;
  uint8_t id_idx = 0;
  uint8_t num_str[4] = {0};

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR); id_idx++){}
      break;

    case AWS_COMMAND_TYPE_SET:
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR); id_idx++){}
      id_idx++;
      break;

    default:
      break;
  }

  for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
  {
    num_str[i] = command_string->command_data[id_idx];
    id_idx ++;
  }
  
  cmd_storage->command_data.gps_freq = atoi(num_str);
  cmd_storage->command_data.gps_freq *= 1000; // convert second to milliseconds
  status = RV_SUCCESS;

  return status;
}

RV_t cmd_parse_gpi(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  RV_t status = RV_FAILURE;

  return status;
}

RV_t cmd_parse_adc(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  RV_t status = RV_FAILURE;

  return status;
}

RV_t cmd_parse_telemetry(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  RV_t status = RV_FAILURE;

  return status;
}

RV_t cmd_parse_rapid_mode(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.RM=1000,10000;
  //GET.RM;
  RV_t status = RV_FAILURE;
  uint8_t id_idx = 0;
  uint8_t freq_str[10] = {0};
  uint8_t timeout_str[10] = {0};

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      status = RV_SUCCESS;
      break;

    case AWS_COMMAND_TYPE_SET:
      // find start arg position '='
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR); id_idx++){}
      // switch to start arg data
      id_idx++;
      // fill freq array
      for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_DELIMITER; i++)
      {
        freq_str[i] = command_string->command_data[id_idx];
        id_idx ++;
      }
      // go to next parameter
      id_idx++;
      // fill timeout array
      for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
      {
        timeout_str[i] = command_string->command_data[id_idx];
        id_idx ++;
      }
      // set rapid mode data
      cmd_storage->command_data.rm_data.rapid_mode_freq = atoi(freq_str);
      cmd_storage->command_data.rm_data.rapid_mode_timeout = atoi(timeout_str);
      cmd_storage->command_data.rm_data.rapid_mode_state = true;

      status = RV_SUCCESS;
      break;

    default:
      break;
  }

  return status;
}



RV_t cmd_set_device_id_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;

  status = set_device_id(cmd_storage->command_data.device_id);
  strcat(responce, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_ERR);
  }
  
  return status;
}

RV_t cmd_get_device_id_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;
  uint16_t dev_id = 0;

  get_device_id(&dev_id);
  sprintf(responce, CMD_PARSER_DEVICE_GET_ID_RESP, dev_id, CMD_PARSER_DEVICE_RESP_OK);
  status = RV_SUCCESS;

  return status;
}

RV_t cmd_set_gps_freq_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;

  status = set_gps_freq(cmd_storage->command_data.gps_freq);

  strcat(responce, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_ERR);
  }
  return status;
}

RV_t cmd_get_gps_freq_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;
  uint32_t gps_freq = 0;

  get_gps_freq(&gps_freq);
  sprintf(responce, CMD_PARSER_DEVICE_GET_GPS_FREQ_RESP, (gps_freq / 1000), CMD_PARSER_DEVICE_RESP_OK);
  status = RV_SUCCESS;

  return status;
}

RV_t cmd_set_can_speed_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;

  status = can_set_speed(cmd_storage->command_data.can_setting);

  strcat(responce, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_ERR);
  }
  return status;
}

RV_t cmd_get_can_speed_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;
  uint32_t gps_freq = 0;

  status = can_get_speed(&cmd_storage->command_data.can_setting);

  if (RV_SUCCESS == status)
  {
    sprintf(responce, CMD_PARSER_DEVICE_GET_CAN_SPEED_RESP,  (uint16_t)cmd_storage->command_data.can_setting.can_id, 
                                                                cmd_storage->command_data.can_setting.can_speed,
                                                                CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    sprintf(responce, CMD_PARSER_DEVICE_GET_CAN_SPEED_RESP,  (uint16_t)cmd_storage->command_data.can_setting.can_id, 
                                                                cmd_storage->command_data.can_setting.can_speed,
                                                                CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_set_rapid_mode_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;

  status = drs_set_rapid_mode(cmd_storage->command_data.rm_data);

  strcat(responce, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_get_rapid_mode_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;
  uint32_t gps_freq = 0;

  status = drs_get_rapid_mode(&cmd_storage->command_data.rm_data);

  if (RV_SUCCESS == status)
  {
    sprintf(responce, CMD_PARSER_DEVICE_GET_RAPID_MODE_RESP,  (uint16_t)cmd_storage->command_data.rm_data.rapid_mode_freq , 
                                                              (uint16_t)cmd_storage->command_data.rm_data.rapid_mode_timeout ,
                                                              CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    sprintf(responce, CMD_PARSER_DEVICE_GET_RAPID_MODE_RESP,  (uint16_t)cmd_storage->command_data.rm_data.rapid_mode_freq , 
                                                              (uint16_t)cmd_storage->command_data.rm_data.rapid_mode_timeout,
                                                              CMD_PARSER_DEVICE_RESP_ERR);  
  }  

  return status;
}

RV_t cmd_set_can_slot_setting_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;
  status = can_ctrl_set_settings_to_slot_for_number(cmd_storage->command_data.can_slot_setting.dr_id, cmd_storage->command_data.can_slot_setting);

  strcat(responce, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(responce, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_get_can_slot_setting_cb(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;

  status = can_ctrl_get_settings_from_slot(cmd_storage->command_data.can_slot_setting.dr_id, &cmd_storage->command_data.can_slot_setting);

  if (RV_SUCCESS == status)
  {
    sprintf(responce, CMD_PARSER_DEVICE_GET_CAN_SLOT_RESP,  (uint16_t)cmd_storage->command_data.can_slot_setting.dr_id, 
                                                            (can_number_t)cmd_storage->command_data.can_slot_setting.can_id, 
                                                            cmd_storage->command_data.can_slot_setting.msg_id, 
                                                            cmd_storage->command_data.can_slot_setting.start_bit,
                                                            cmd_storage->command_data.can_slot_setting.stop_bit,
                                                            (can_ctrl_collection_type_t)cmd_storage->command_data.can_slot_setting.collection_type,
                                                            (uint16_t)cmd_storage->command_data.can_slot_setting.frequency_ms / 1000, 
                                                            CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    sprintf(responce, CMD_PARSER_DEVICE_GET_CAN_SLOT_RESP,  (uint16_t)cmd_storage->command_data.can_slot_setting.dr_id, 
                                                            (can_number_t)cmd_storage->command_data.can_slot_setting.can_id, 
                                                            cmd_storage->command_data.can_slot_setting.msg_id, 
                                                            cmd_storage->command_data.can_slot_setting.start_bit,
                                                            cmd_storage->command_data.can_slot_setting.stop_bit,
                                                            (can_ctrl_collection_type_t)cmd_storage->command_data.can_slot_setting.collection_type,
                                                            (uint16_t)cmd_storage->command_data.can_slot_setting.frequency_ms / 1000, 
                                                            CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}
