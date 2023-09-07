/**
  ******************************************************************************
  * @file    aws_data_parser.h
  * @brief   This file contains all the function prototypes for
  *          the aws_data_parser.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __AWS_DATA_PARSER__
#define __AWS_DATA_PARSER__

#ifdef __cplusplus
extern "C" {
#endif

#include "aws_data_mngr.h"
#include "common_types.h"

RV_t cmd_parse_data_record(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_device_id(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_can_bitrate(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_gps_freq(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_gpi(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_adc(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_telemetry(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_rapid_mode(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);


RV_t cmd_set_device_id(aws_config_command_t *cmd_storage);
RV_t cmd_get_device_id(aws_config_command_t *cmd_storage, uint8_t *responce);

#ifdef __cplusplus
}
#endif

#endif /* __AWS_DATA_PARSER__ */