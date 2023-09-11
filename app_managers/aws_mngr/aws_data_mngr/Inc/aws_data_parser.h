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

#define CMD_PARSER_DEVICE_RESP_OK               "OK"
#define CMD_PARSER_DEVICE_RESP_ERR              "ERROR"

#define CMD_PARSER_DEVICE_GET_ID_RESP           "CFG.DID=%x;%s;\n"
#define CMD_PARSER_DEVICE_SET_ID_RESP           "SET.DID=%s;%s;\n"

#define CMD_PARSER_DEVICE_GET_GPS_FREQ_RESP     "CFG.GPS=%d;%s;\n"
#define CMD_PARSER_DEVICE_SET_GPS_FREQ_RESP     "SET.GPS=%d;%s;\n"

#define CMD_PARSER_DEVICE_GET_CAN_SPEED_RESP    "CFG.CAN%d=%d;%s;\n"
#define CMD_PARSER_DEVICE_SET_CAN_SPEED_RESP    "SET.CAN%d=%d;%s;\n"

#define CMD_PARSER_DEVICE_GET_RAPID_MODE_RESP   "CFG.RM=%d,%d;%s;\n"
#define CMD_PARSER_DEVICE_SET_RAPID_MODE_RESP   "SET.RM=%d,%d;%s;\n"

RV_t cmd_parse_data_record(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_device_id(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_can_bitrate(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_gps_freq(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_gpi(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_adc(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_telemetry(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_rapid_mode(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);


RV_t cmd_set_device_id_cb(aws_config_command_t *cmd_storage, uint8_t *responce);
RV_t cmd_get_device_id_cb(aws_config_command_t *cmd_storage, uint8_t *responce);

RV_t cmd_set_gps_freq_cb(aws_config_command_t *cmd_storage, uint8_t *responce);
RV_t cmd_get_gps_freq_cb(aws_config_command_t *cmd_storage, uint8_t *responce);

RV_t cmd_set_can_speed_cb(aws_config_command_t *cmd_storage, uint8_t *responce);
RV_t cmd_get_can_speed_cb(aws_config_command_t *cmd_storage, uint8_t *responce);

RV_t cmd_set_rapid_mode_cb(aws_config_command_t *cmd_storage, uint8_t *responce);
RV_t cmd_get_rapid_mode_cb(aws_config_command_t *cmd_storage, uint8_t *responce);

#ifdef __cplusplus
}
#endif

#endif /* __AWS_DATA_PARSER__ */