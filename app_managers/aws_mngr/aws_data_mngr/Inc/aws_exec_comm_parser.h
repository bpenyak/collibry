/**
  ******************************************************************************
  * @file    aws_exec_comm_parser.h
  * @brief   This file contains all the function prototypes for
  *          the aws_exec_comm_parser.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __AWS_EXEC_DATA_PARSER__
#define __AWS_EXEC_DATA_PARSER__

#ifdef __cplusplus
extern "C" {
#endif

#include "aws_data_mngr.h"
#include "common_types.h"

#define CMD_PARSER_EXEC_CMD_RESP_OK              "OK;\n"
#define CMD_PARSER_EXEC_CMD_RESP_ERR             "ERROR;\n"

#define CMD_PARSER_EXEC_CMD_GET_SMS_RESP          "SMS.GET=%d,%s;%s"
#define CMD_PARSER_EXEC_CMD_DBG_LOG_RESP          "DEBUG.LOG=%d;%s"
#define CMD_PARSER_EXEC_CMD_CAN_LOG_RESP          "SEND.CAN%d=%s"


RV_t cmd_parse_set_sms_msg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_set_can_msg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_set_dbg_log(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_send_otwc_msg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_enable_rm(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_exec_reboot_msg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);

RV_t cmd_set_sms_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_sms_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_can_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_can_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_dbg_log_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_dbg_log_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_send_otwc_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_resp_otwc_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_rm_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_rm_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_exec_reboot_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_exec_reboot_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response);

#ifdef __cplusplus
}
#endif

#endif /* __AWS_EXEC_DATA_PARSER__ */
