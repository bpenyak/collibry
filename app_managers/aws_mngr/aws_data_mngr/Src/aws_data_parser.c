#include "aws_data_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

RV_t cmd_parse_data_record(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  RV_t status = RV_FAILURE;
  //status = RV_SUCCESS;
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
  if (RV_SUCCESS == status)
  {
    sprintf(responce, CMD_PARSER_DEVICE_SET_ID_RESP, cmd_storage->command_data.device_id, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    sprintf(responce, CMD_PARSER_DEVICE_SET_ID_RESP, cmd_storage->command_data.device_id, CMD_PARSER_DEVICE_RESP_ERR);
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
  if (RV_SUCCESS == status)
  {
    sprintf(responce, CMD_PARSER_DEVICE_SET_GPS_FREQ_RESP, (cmd_storage->command_data.gps_freq / 1000), CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    sprintf(responce, CMD_PARSER_DEVICE_SET_GPS_FREQ_RESP, (cmd_storage->command_data.gps_freq / 1000), CMD_PARSER_DEVICE_RESP_ERR);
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
  if (RV_SUCCESS == status)
  {
    sprintf(responce, CMD_PARSER_DEVICE_SET_CAN_SPEED_RESP,  (uint16_t)cmd_storage->command_data.can_setting.can_id, 
                                                              cmd_storage->command_data.can_setting.can_speed,
                                                              CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    sprintf(responce, CMD_PARSER_DEVICE_SET_CAN_SPEED_RESP,  (uint16_t)cmd_storage->command_data.can_setting.can_id, 
                                                              cmd_storage->command_data.can_setting.can_speed,
                                                              CMD_PARSER_DEVICE_RESP_ERR);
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

  if (RV_SUCCESS == status)
  {
    sprintf(responce, CMD_PARSER_DEVICE_SET_RAPID_MODE_RESP,  (uint16_t)(cmd_storage->command_data.rm_data.rapid_mode_freq), 
                                                                (uint16_t)(cmd_storage->command_data.rm_data.rapid_mode_timeout), 
                                                                CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
      sprintf(responce, CMD_PARSER_DEVICE_SET_RAPID_MODE_RESP,  (uint16_t)(cmd_storage->command_data.rm_data.rapid_mode_freq), 
                                                                (uint16_t)(cmd_storage->command_data.rm_data.rapid_mode_timeout), 
                                                                CMD_PARSER_DEVICE_RESP_ERR);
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
