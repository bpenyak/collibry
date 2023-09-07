#include "aws_data_parser.h"

RV_t cmd_parse_data_record(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  RV_t status = RV_FAILURE;

  return status;
}

RV_t cmd_parse_device_id(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.DID=4;
  RV_t status = RV_FAILURE;
  uint8_t id_idx = 0;
  uint8_t num_str[10] = {0};

  
  for (; command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR; id_idx++){}
  id_idx++;
  
  for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_END; i++)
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
  RV_t status = RV_FAILURE;

  return status;
}

RV_t cmd_parse_gps_freq(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.GPS=5;
  RV_t status = RV_FAILURE;
//  uint8_t id_idx = 0;
//  uint8_t num_str[4] = {0};
//
//  for (; command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR; id_idx++){}
//  id_idx++;
//
//  for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_END; i++)
//  {
//    num_str[i] = command_string->command_data[id_idx];
//    id_idx ++;
//  }
//
//  cmd_storage->command_data.gps_freq = atoi(num_str);
//  cmd_storage->command_data.gps_freq *= 1000; // convert second to milliseconds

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
  RV_t status = RV_FAILURE;

  return status;
}

RV_t cmd_set_device_id(aws_config_command_t *cmd_storage)
{
  RV_t status = RV_FAILURE;

  status = set_device_id(cmd_storage->command_data.device_id);

  return status;
}

RV_t cmd_get_device_id(aws_config_command_t *cmd_storage, uint8_t *responce)
{
  RV_t status = RV_FAILURE;

  return status;
}
