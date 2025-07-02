#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aws_exec_comm_parser.h"
#include "mem_helper.h"
#include "lte_gps_control.h"
#include "remote_logs.h"
#include "sd_card_mngr.h"

RV_t cmd_parse_set_sms_msg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SEND.SMS=+491231231234,”Hello Lorenz!”;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_COMMAND_MAX_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_SET_SMS_MSG));
  data_idx += strlen(aws_get_subcommand_str(AWS_SET_SMS_MSG));
  //find start argument position
  for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
  {
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  data_idx++;
  //set SMS number collection type
  i = 0;
  memset(data_str, 0, sizeof(data_str));
  find_cnt = 0;

  for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
  {
    find_cnt ++;
	  data_str[i++] = command_string->command_data[data_idx];
    if (find_cnt >= AWS_DATA_COMMAND_MAX_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  sdrammemcpy(&cmd_storage->command_data.sms_data.sms_number_str, data_str , strlen(data_str));
  data_idx++;
  //set sms msg data
  i = 0;
  find_cnt = 0;
  memset(data_str, 0, sizeof(data_str));
  for (; command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR; data_idx++)
  {
	  find_cnt ++;
    data_str[i++] = command_string->command_data[data_idx];
    if (find_cnt >= AWS_DATA_COMMAND_MAX_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  sdrammemcpy(&cmd_storage->command_data.sms_data.sms_msg_str, data_str , strlen(data_str));
  
  return status;
}

RV_t cmd_parse_set_can_msg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SEND.CAN1=630,5,AA,BB,11,22,33;
  can_data_t  request_data;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_COMMAND_MAX_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_SET_CAN_MSG));
  data_idx += strlen(aws_get_subcommand_str(AWS_SET_CAN_MSG));
  //find start argument position
  for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
  {
    data_str[i] = command_string->command_data[data_idx];
    i++;

    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  //set CAN number
  cmd_storage->command_data.can_exec_data.can_id = (can_number_t)atoi(data_str);
  data_idx++;

  //set CAN msg ID
  i = 0;
  find_cnt = 0;
  memset(data_str, 0, sizeof(data_str));
  for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
  {
    data_str[i++] = command_string->command_data[data_idx];
    
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }

  bool id_possib_flag = true;
  for (size_t j = 0; j < i; j++)
  {
    if(0 == isxdigit(data_str[j]))
    {
      cmd_storage->command_data.can_exec_data.msg_id = CAN_2_ID_END + 1;
      id_possib_flag = false;
    }
  }

  if(true == id_possib_flag)
  {
	cmd_storage->command_data.can_exec_data.msg_id = (uint32_t)strtol(data_str, NULL, 16);
  }
  data_idx++;

  //set data payload
  i = 0;
  find_cnt = 0;
  memset(data_str, 0, sizeof(data_str));
  for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
  {
	  data_str[i++] = command_string->command_data[data_idx];
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  cmd_storage->command_data.can_exec_data.msg_len = atoi(data_str);
  data_idx++;

  //set msg data
  i = 0;
  find_cnt = 0;
  memset(data_str, 0, sizeof(data_str));
  for (; command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR; data_idx++)
  {
	  data_str[i++] = command_string->command_data[data_idx];
    find_cnt ++;
    if (find_cnt >= AWS_DATA_COMMAND_MAX_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  //parsing CAN payload
  i = 0;
  uint8_t payload_position = 0;
  uint8_t data_buf[3] = {0};
  for (size_t j = 0; (j < strlen(data_str) + 1) && (payload_position < CAN_MAX_DATA_LEN); j++)
  {
    if ((data_str[j] != AWS_DATA_MSG_ARG_DELIMITER)
      && (data_str[j] != AWS_DATA_MSG_ARG_END))
    {
      data_buf[i++] = data_str[j];
    }
    else
    {
      cmd_storage->command_data.can_exec_data.msg_data[payload_position] = (uint32_t)strtol(data_buf, NULL, 16);
      payload_position++;
      i = 0;
      memset(data_buf, 0, sizeof(data_buf));
    }

  }

  return status;
}

RV_t cmd_parse_set_dbg_log(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //DEBUG.LOG=1;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_COMMAND_MAX_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_SET_DBG_LOG));
  data_idx += strlen(aws_get_subcommand_str(AWS_SET_DBG_LOG));
  //find start argument position
  for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
  {
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  data_idx++;
  //set DBG lod gtatus
  i = 0;
  find_cnt = 0;
  memset(data_str, 0, sizeof(data_str));
  for (; command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR; data_idx++)
  {
	  data_str[i++] = command_string->command_data[data_idx];
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }

  if (isNumeric(data_str) && (i > 0))
  {
    cmd_storage->command_data.dbg_log_status = atoi(data_str);
  }
  else
  {
    cmd_storage->command_data.dbg_log_status = 3;
  }

  return status;
}

RV_t cmd_parse_send_otwc_msg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SEND.OTWC=1;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_COMMAND_MAX_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_SEND_OTWC_MSG));
  data_idx += strlen(aws_get_subcommand_str(AWS_SEND_OTWC_MSG));
  //find start argument position
  for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
  {
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  data_idx++;

  i = 0;
  find_cnt = 0;
  memset(data_str, 0, sizeof(data_str));
  for (; command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR; data_idx++)
  {
	  data_str[i++] = command_string->command_data[data_idx];
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }

  if (isNumeric(data_str) && (i > 0))
  {
    cmd_storage->command_data.otwc_data.slot_id = atoi(data_str);
  }
  else
  {
    cmd_storage->command_data.otwc_data.slot_id = OTWC_CFG_LENGHT;
  }

  return status;
}

RV_t cmd_parse_enable_rm(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //RM=1;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_COMMAND_MAX_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_ENABLE_RAPID_MODE));
  data_idx += strlen(aws_get_subcommand_str(AWS_ENABLE_RAPID_MODE));
  //find start argument position
  for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
  {
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  data_idx++;

  i = 0;
  find_cnt = 0;
  memset(data_str, 0, sizeof(data_str));
  for (; command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR; data_idx++)
  {
	  data_str[i++] = command_string->command_data[data_idx];
    find_cnt ++;
    if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }

  if (isNumeric(data_str) && (i > 0))
  {
    cmd_storage->command_data.rm_state = atoi(data_str);
  }
  else
  {
    cmd_storage->command_data.rm_state = 3;
  }

  return status;
}

RV_t cmd_set_sms_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  //TODO: transmit sms func

  if((is_valid_phone_number(cmd_storage->command_data.sms_data.sms_number_str) &&
		  (0 < strlen(cmd_storage->command_data.sms_data.sms_msg_str))) &&
		  (LTE_MODULE_MAX_SMS_LENGTH > strlen(cmd_storage->command_data.sms_data.sms_msg_str)))
  {
    lte_gps_sms_item sms_data = {0};

    for (int i=0; i< strlen(cmd_storage->command_data.sms_data.sms_msg_str); i++) 
    {
      if (cmd_storage->command_data.sms_data.sms_msg_str[i] > 127)
      {
        strcat(response, cmd_storage->command_in_str);
        strcat(response, "SYMBOLS IS NOT CORRECT CHECK YOUR MESSAGE TEXT. "CMD_PARSER_EXEC_CMD_RESP_ERR);
        return RV_FAILURE;
      }
    }

    sprintf (sms_data.phone_number, "%s", cmd_storage->command_data.sms_data.sms_number_str);
    sprintf (sms_data.data_message, "%s", cmd_storage->command_data.sms_data.sms_msg_str);

    if(send_sms_to_queue(&sms_data))
    {
      status = RV_SUCCESS;
    }
  }

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_ERR);
  }
  return status;
}

RV_t cmd_get_sms_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
 
  status = RV_SUCCESS;
  //TODO: get sms func
  if (RV_SUCCESS == status)
  {
    sprintf(response, CMD_PARSER_EXEC_CMD_GET_SMS_RESP, 1,
                                                        "SMS_RESP_TEST_OK",
                                                        CMD_PARSER_EXEC_CMD_RESP_OK);
  }
  else
  {
    sprintf(response, CMD_PARSER_EXEC_CMD_GET_SMS_RESP, 1,
                                                        "SMS_RESP_TEST_ERR",
                                                        CMD_PARSER_EXEC_CMD_RESP_ERR);
  }

  return status;
}

RV_t cmd_set_can_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  if (RV_SUCCESS == can_controll_send_data_validator(cmd_storage->command_data.can_exec_data))
  {
    status = can_data_xmtr_send(cmd_storage->command_data.can_exec_data);

      strcat(response, cmd_storage->command_in_str);
      if (RV_SUCCESS == status)
      {
        strcat(response, CMD_PARSER_EXEC_CMD_RESP_OK);
      }
      else
      {
        strcat(response, CMD_PARSER_EXEC_CMD_RESP_ERR);
      }
  }
  else
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_ERR);
  }
  return status;
}

RV_t cmd_get_can_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  //TODO: can get msg
  status = RV_SUCCESS;
 
  if (RV_SUCCESS == status)
  {
    sprintf(response, CMD_PARSER_EXEC_CMD_CAN_LOG_RESP, cmd_storage->command_data.can_exec_data.can_id,
                                                        CMD_PARSER_EXEC_CMD_RESP_OK);
  }
  else
  {
    sprintf(response, CMD_PARSER_EXEC_CMD_CAN_LOG_RESP, cmd_storage->command_data.can_exec_data.can_id,
                                                        CMD_PARSER_EXEC_CMD_RESP_ERR);
  }

  return status;
}

RV_t cmd_set_dbg_log_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  if ((cmd_storage->command_data.dbg_log_status >= 0) 
      && (cmd_storage->command_data.dbg_log_status <= 1) )
  {
    remote_logs_enable(cmd_storage->command_data.dbg_log_status);
    status = RV_SUCCESS;
  }

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_ERR);
  }
  return status;
}

RV_t cmd_get_dbg_log_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  uint8_t dbg_log_stat = 0;

  dbg_log_stat = aws_data_mngr_dbg_lod_stat_get();

  if ((dbg_log_stat >= 0)
    && ( dbg_log_stat <= 1))
  {
    status = RV_SUCCESS;
  }
  
  if (RV_SUCCESS == status)
  {
    sprintf(response, CMD_PARSER_EXEC_CMD_DBG_LOG_RESP, dbg_log_stat,
                                                        CMD_PARSER_EXEC_CMD_RESP_OK);
  }
  else
  {
    sprintf(response, CMD_PARSER_EXEC_CMD_DBG_LOG_RESP, dbg_log_stat,
                                                        CMD_PARSER_EXEC_CMD_RESP_ERR);
  }

  return status;
}

RV_t cmd_send_otwc_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  if (cmd_storage->command_data.otwc_data.slot_id < OTWC_CFG_LENGHT)
  {
    status = otwc_requested_data(cmd_storage->command_data.otwc_data.slot_id);
  }

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_ERR);
  }
  
  return status;
}

RV_t cmd_resp_otwc_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
    RV_t status = RV_FAILURE;

    return status;
}

RV_t cmd_set_rm_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  if ((cmd_storage->command_data.rm_state >= 0) 
      && (cmd_storage->command_data.rm_state <= 1) )
  {
    drs_rapid_mode_enable(cmd_storage->command_data.rm_state);
    status = RV_SUCCESS;
  }

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_EXEC_CMD_RESP_ERR);
  }
  return status;
}

RV_t cmd_get_rm_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
    RV_t status = RV_FAILURE;

    return status;
}

RV_t cmd_parse_exec_reboot_msg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  (void)command_string;
  (void)cmd_storage;

  return RV_SUCCESS;
}

RV_t cmd_set_exec_reboot_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  sd_card_prepare_to_reboot(true);
  strcat(response, cmd_storage->command_in_str);
  strcat(response, CMD_PARSER_EXEC_CMD_RESP_OK);
  return RV_SUCCESS;
}

RV_t cmd_get_exec_reboot_msg_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  (void)cmd_storage;
  (void)response;

  return RV_FAILURE;
}
