#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aws_conf_comm_parser.h"
#include "mem_helper.h"

RV_t cmd_parse_data_record(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.DR10=1,5F6,0,A,0,5;
  //GET.DR10;

  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {'\0'};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      //fill temp data array IDs data
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      if (isNumeric(data_str)
          && (atoi(data_str) < CAN_CTRL_SLOT_LENGH)
          && (atoi(data_str) >= 0)
		  && (i > 0))
      {
        cmd_storage->command_data.can_slot_setting.dr_id = atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.can_slot_setting.dr_id = CAN_CTRL_SLOT_LENGH;
      }
      break;

    case AWS_COMMAND_TYPE_SET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_DATA_RECORD));
      //fill temp data array IDs data
      find_cnt = 0;
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      //find index of start data
      //set slot_id data
      if (isNumeric(data_str))
      {
        cmd_storage->command_data.can_slot_setting.dr_id = atoi(data_str);
        data_idx++;
      }
      else
      {
        cmd_storage->command_data.can_slot_setting.dr_id = CAN_CTRL_SLOT_LENGH;
      }
      //set can_id data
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
      cmd_storage->command_data.can_slot_setting.can_id = atoi(data_str);
      data_idx++;
      // set msg ID data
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

      bool is_not_hex = false;
      for (size_t i = 0; i < strlen(data_str); i++)
      {
        if(0 == isxdigit(data_str[i]))
        {
          cmd_storage->command_data.can_slot_setting.msg_id = CAN_1_ID_END + 1;
          is_not_hex = true;
          break;
        }
      }

      if (!is_not_hex)
      {
        cmd_storage->command_data.can_slot_setting.msg_id = strtol(data_str, NULL, 16);
      }
      
      data_idx++;
      //set start bit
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
      cmd_storage->command_data.can_slot_setting.start_bit = atoi(data_str);
      data_idx++;
      //set stop bit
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
      if (atoi(data_str) < 255)
      {
        cmd_storage->command_data.can_slot_setting.stop_bit = atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.can_slot_setting.stop_bit = 255;
      }

      data_idx++;
      //set collection type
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
      if (isNumeric(data_str) 
          && (atoi(data_str) < CAN_CTRL_COLLECT_TYPE_COUNT))
      {
        cmd_storage->command_data.can_slot_setting.collection_type = (can_ctrl_collection_type_t)atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.can_slot_setting.collection_type = CAN_CTRL_COLLECT_TYPE_COUNT;
      }
      
      
      data_idx++;
      //set frequency in ms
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
      if (((atoi(data_str) >= (CAN_CTRL_MIN_COLLECT_TIME_MS / 1000)) && (atoi(data_str) <= (CAN_CTRL_MAX_COLLECT_TIME_MS / 1000)) ) 
        || (atoi(data_str) == 0))
      {
        cmd_storage->command_data.can_slot_setting.frequency_ms = (atoi(data_str)) * 1000;
      }
      else
      {
        cmd_storage->command_data.can_slot_setting.frequency_ms = CAN_CTRL_MAX_COLLECT_TIME_MS + 1;
      }
      break;

    default:
      break;
  }

  return status;
}

RV_t cmd_parse_device_id(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.DID=4;
  //GET.DID;
  RV_t status = RV_SUCCESS;
  uint8_t id_idx = 0;
  uint8_t num_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      status = RV_SUCCESS;
      break;

    case AWS_COMMAND_TYPE_SET:
      // for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR); id_idx++)
      // {
      //   find_cnt ++;
      //   if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
      //   {
      //     status = RV_FAILURE;
      //     break;
      //   }
      // }
      // id_idx++;
      // find_cnt = 0;
      // for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
      // {
      //   num_str[i] = command_string->command_data[id_idx];
      //   id_idx ++;
      //   find_cnt ++;
      //   if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
      //   {
      //     status = RV_FAILURE;
      //     break;
      //   }
      // }

      // sdrammemcpy(cmd_storage->command_data.device_id, num_str, strlen(num_str));
      //TODO: command set DID not avalaible
      status = RV_FAILURE;
      break;

    default:
      break;
  }
  
  return status;
}

RV_t cmd_parse_can_bitrate(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.CAN1=500;
  //GET.CAN1;
  
  RV_t status = RV_SUCCESS;
  can_number_t can_id = CAN_UNDEF;
  uint8_t num_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};

  uint8_t id_idx = 0;
  uint16_t find_cnt = 0;

  uint8_t temp_data = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR); id_idx++)
      {
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      id_idx--;
      
      num_str[0] = command_string->command_data[id_idx];      

      if (isNumeric(num_str))
      {
        uint8_t temp_can_num = (can_number_t)atoi(&command_string->command_data[id_idx]);
        if ((temp_can_num < CAN_MAX_VAL) 
          && (temp_can_num > CAN_UNDEF))
        {
          cmd_storage->command_data.can_setting.can_id = (can_number_t)temp_can_num;
        }
        else
        {
          cmd_storage->command_data.can_setting.can_id = CAN_UNDEF;
        }
        
      }
      else
      {
        if (NULL != strstr(command_string->command_data, CMD_GET_ALL_CAN_SETTINGS))
        {
          cmd_storage->command_data.can_setting.can_id = CAN_MAX_VAL;
        }
      }      
      break;

    case AWS_COMMAND_TYPE_SET:
      find_cnt = 0;
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR); id_idx++)
      {
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      id_idx--;
      
      cmd_storage->command_data.can_setting.can_id = (can_number_t)atoi(&command_string->command_data[id_idx]);
      id_idx +=2;
      find_cnt = 0;
      for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
      {
        num_str[i] = command_string->command_data[id_idx];
        id_idx ++;
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }  
      
      cmd_storage->command_data.can_setting.can_speed = atoi(num_str);
      
      break;

    default:
      break;
  }
  
  return status;
}

RV_t cmd_parse_gps_freq(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.GPS=5;
  //GET.GPS;
  RV_t status = RV_SUCCESS;
  uint8_t id_idx = 0;
  uint8_t num_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      status = RV_SUCCESS;
      break;

    case AWS_COMMAND_TYPE_SET:
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR); id_idx++)
      {
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      id_idx++;
      size_t i = 0;
      for (; command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
      {
        num_str[i] = command_string->command_data[id_idx];
        id_idx ++;
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }

      if ((i != 0)
          && (isNumeric(num_str)))
      {
        cmd_storage->command_data.gps_freq = atoi(num_str);
        cmd_storage->command_data.gps_freq *= 1000; // convert second to milliseconds
      }
      else
      {
        cmd_storage->command_data.gps_freq = GPS_MAX_SEND_DATARECORD_DELAY_MS + 1; 
      }

      break;

    default:
      break;
  }

  return status;
}

RV_t cmd_parse_gpi(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.GPI2=0,2;
  //GET.GPI2;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_GPI));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_GPI));
      //fill  GPIO pin data
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }

      if(i == 0)
      {
        cmd_storage->command_data.gpio.io_pin = GPIO_IO_MAX_VAL;
      }
      else if (isNumeric(data_str))
      {
        cmd_storage->command_data.gpio.io_pin = ((atoi(data_str)) + (GPIO_OUT_3 + 1));
      }
      else 
      {
        cmd_storage->command_data.gpio.io_pin = GPIO_OUT_0; //set vrong val
      }
      break;

    case AWS_COMMAND_TYPE_SET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_GPI));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_GPI));
      //fill temp data array GPI number data
      find_cnt = 0;
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      //find index of start data
      //set GPI number data
      if ((isNumeric(data_str))
          && (i > 0)
          && (atoi(data_str) >= 0))
      {
        cmd_storage->command_data.gpio.io_pin = atoi(data_str) + (GPIO_OUT_3 + 1);
      }
      else
      {
        cmd_storage->command_data.gpio.io_pin = GPIO_IO_MAX_VAL;
      }
            
      data_idx++;
      //set GPIO collection behavior data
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

      if ((isNumeric(data_str))
          && (i > 0))
      {
        cmd_storage->command_data.gpio.gpio_bhwr = (gpio_work_t)atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.gpio.gpio_bhwr =  GPIO_BHWR_MAX_VAL;
      }
      
      data_idx++;
      //set GPIO timeout data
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

      if ((isNumeric(data_str))
          && (i > 0))
      {
        cmd_storage->command_data.gpio.timeout = atoi(data_str); // set timeout in milliseconds
      }
      else
      {
        cmd_storage->command_data.gpio.timeout = (GPIO_MNGR_MAX_GPIO_TIMEOUT_MS / 1000) + 1;
      }
      
      break;

    default:
      break;
  }
  return status;
}

RV_t cmd_parse_gpo(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.GPO2=0,2,1;
  //GET.GPO2;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_GPO));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_GPO));
      //fill  GPO pin data
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }

      if (i == 0)
      {
    	  cmd_storage->command_data.gpio.io_pin = GPIO_IO_MAX_VAL;
      }
      else if (isNumeric(data_str))
      {
    	  cmd_storage->command_data.gpio.io_pin = atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.gpio.io_pin = GPIO_IN_0; // set wrong val
      }
      break;

    case AWS_COMMAND_TYPE_SET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_GPO));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_GPO));
      //fill temp data array GPI number data
      find_cnt = 0;
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      //find index of start data
      //set GPI number data

      if ((isNumeric(data_str))
          && (i > 0))
      {
        cmd_storage->command_data.gpio.io_pin = atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.gpio.io_pin = GPIO_IO_MAX_VAL;
      }

      data_idx++;
      //set GPO pin state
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

      if (isNumeric(data_str) && (i > 0))
      {
        cmd_storage->command_data.gpio.PinState = (GPIO_PinState)atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.gpio.PinState = GPIO_PIN_MAX_VAL;
      }      
      data_idx++;
      //set GPO behavior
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

      if (isNumeric(data_str) && (i > 0))
      {
        cmd_storage->command_data.gpio.gpio_bhwr = (gpio_behavior_t)atoi(data_str); 
      }
      else
      {
        cmd_storage->command_data.gpio.gpio_bhwr = GPIO_BHWR_MAX_VAL;
      }
    
      data_idx++;
      //set GPO timeout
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

      if ((isNumeric(data_str)) && (i > 0))
      {
        cmd_storage->command_data.gpio.timeout = atoi(data_str); // convert seconds to milliseconds 
      }
      else
      {
        cmd_storage->command_data.gpio.timeout = (GPIO_MNGR_MAX_GPIO_TIMEOUT_MS / 1000) + 1;
      }
      
      break;

    default:
      break;
  }
  return status;
}

RV_t cmd_parse_adc(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.ADC2=0,2,1;
  //GET.ADC2;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_ADC));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_ADC));
      //fill  GPO pin data
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }

      if (i == 0)
      {
        cmd_storage->command_data.gpio.io_pin = GPIO_IO_MAX_VAL;
      }
      else if( isNumeric(data_str))
      {
        cmd_storage->command_data.gpio.io_pin = atoi(data_str) + (GPIO_IN_3 + 1);
      }
      else
      {
        cmd_storage->command_data.gpio.io_pin = GPIO_IN_0; // wrong value
      }
      break;

    case AWS_COMMAND_TYPE_SET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_ADC));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_ADC));
      //fill temp data array GPI number data
      find_cnt = 0;
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      //find index of start data
      //set ADC number data
      if (isNumeric(data_str) && (i > 0))
      {
        cmd_storage->command_data.gpio.io_pin = atoi(data_str) + (GPIO_IN_3 + 1);
      }
      else
      {
        cmd_storage->command_data.gpio.io_pin = GPIO_IO_MAX_VAL;
      }
      
      data_idx++;
      //set ADC collection type pin state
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

      if (isNumeric(data_str) && (i > 0))
      {
        cmd_storage->command_data.gpio.gpio_bhwr = (gpio_behavior_t)atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.gpio.gpio_bhwr = GPIO_BHWR_MAX_VAL;
      }
      
      
      data_idx++;
      //set ADC timeout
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
        cmd_storage->command_data.gpio.timeout = atoi(data_str); // convert seconds to milliseconds 
      }
      else
      {
        cmd_storage->command_data.gpio.timeout = GPIO_MNGR_MAX_ADC_TIMEOUT_MS + 1;
      }
      
      break;

    default:
      break;
  }
  return status;
}

RV_t cmd_parse_telemetry(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.TM=0,50;
  //GET.TM;
  RV_t status = RV_SUCCESS;
  uint64_t end_pos = 0;
  uint64_t start_pos = 0;

  uint8_t data_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint8_t data_idx = 0;
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
    
      status = RV_SUCCESS;
      break;

    case AWS_COMMAND_TYPE_SET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_TELEMETRY));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_TELEMETRY));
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
      //set TM collection type 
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
      if (isNumeric(data_str) && (i > 0) && (atoi(data_str) < DRS_TELEMETRY_COLLECTION_COUNT))
      {
        cmd_storage->command_data.telemetry_conf.telemetry_collect_type = (drs_telemetry_collection_t)atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.telemetry_conf.telemetry_collect_type = DRS_TELEMETRY_COLLECTION_COUNT;
      }
      
      data_idx++;
      //set timeout / number of collect data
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

      if (isNumeric(data_str) && (i > 0) && (atoi(data_str) > 0))
      {
        cmd_storage->command_data.telemetry_conf.telemetry_conf_data = atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.telemetry_conf.telemetry_conf_data = DRS_MAX_TELEMETRY_CONF_TIME + 1;
      }
      break;

    default:
      break;
  }
  return status;
}

RV_t cmd_parse_rapid_mode(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.RM=15,30;
  //GET.RM;
  RV_t status = RV_SUCCESS;
  uint8_t id_idx = 0;
  uint8_t freq_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint8_t timeout_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      status = RV_SUCCESS;
      break;

    case AWS_COMMAND_TYPE_SET:
      // find start arg position '='
      for (; (command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_SEPARATOR); id_idx++)
      {
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      // switch to start arg data
      id_idx++;
      find_cnt = 0;
      // fill freq array
      for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_ARG_DELIMITER; i++)
      {
        freq_str[i] = command_string->command_data[id_idx];
        id_idx ++;
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      // go to next parameter
      id_idx++;
      find_cnt = 0;
      // fill timeout array
      for (size_t i = 0; command_string->command_data[id_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
      {
        timeout_str[i] = command_string->command_data[id_idx];
        id_idx ++;
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      // set rapid mode data

      if (isNumeric(freq_str))
      {
        cmd_storage->command_data.rm_data.rapid_mode_freq = atoi(freq_str);
      }
      else
      {
        cmd_storage->command_data.rm_data.rapid_mode_freq = DRS_MAX_RM_FREQ_S + 1;
      }
      
      if (isNumeric(timeout_str))
      {
        cmd_storage->command_data.rm_data.rapid_mode_timeout = atoi(timeout_str);
      }
      else
      {
        cmd_storage->command_data.rm_data.rapid_mode_timeout = DRS_MAX_RM_TIMEOUT_S + 1;
      }
      
      break;

    default:
      break;
  }

  return status;
}

RV_t cmd_parse_otwc_data(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  //SET.OTWC1=1,620,621,8,11,22,33,44,55,66,77,88,1;
  //GET.OTWC1;
  RV_t status = RV_SUCCESS;
  uint8_t data_idx = 0;
  uint8_t data_str[AWS_DATA_MAX_FIND_SEPARATOR_SIZE] = {0};
  uint8_t i = 0;
  uint16_t find_cnt = 0;

  switch (cmd_storage->command_type)
  {
    case AWS_COMMAND_TYPE_GET:
      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_OTWC_DATA));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_OTWC_DATA));
      //fill OTWC data
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_STR_TERMINATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }

      if (i == 0)
      {
        cmd_storage->command_data.otwc_data.slot_id = OTWC_CFG_LENGHT;
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_INIT;
      }
      else if(isNumeric(data_str))
      {
        cmd_storage->command_data.otwc_data.slot_id = atoi(data_str);
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_INIT;
      }  
      else
      {
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
      }
      break;

    case AWS_COMMAND_TYPE_SET:
      cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_INIT;

      data_idx = get_start_index_substr_in_str(command_string->command_data, aws_get_subcommand_str(AWS_CONFIG_OTWC_DATA));
      data_idx += strlen(aws_get_subcommand_str(AWS_CONFIG_OTWC_DATA));
      //fill temp data array IDs data
      find_cnt = 0;
      for (; (command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_SEPARATOR); data_idx++)
      {
        data_str[i++] = command_string->command_data[data_idx];
        find_cnt ++;
        if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      //find index of start data
      //set slot_id data
      if (isNumeric(data_str) && ( i > 0))
      {
        cmd_storage->command_data.otwc_data.slot_id = atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.can_slot_setting.dr_id = OTWC_CFG_LENGHT;
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
        break;
      }
      data_idx++;
      //set can_id data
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

      bool is_not_hex = false;
      if (i > 0)
      {
        for (size_t i = 0; i < strlen(data_str); i++)
        {
          if(0 == isxdigit(data_str[i]))
          {
            cmd_storage->command_data.otwc_data.request_descr.can_id= CAN_MAX_VAL;
            is_not_hex = true;
            cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
            break;
          }
          cmd_storage->command_data.otwc_data.request_descr.can_id= atoi(data_str);
        }
      }
      else
      {
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
        break;
      }
            
      data_idx++;
      // set request msg ID data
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

      is_not_hex = false;
      if (i > 0)
      {
        for (size_t i = 0; i < strlen(data_str); i++)
        {
          if(0 == isxdigit(data_str[i]))
          {
            cmd_storage->command_data.otwc_data.request_descr.msg_id = CAN_1_ID_END + 1;
            is_not_hex = true;
            cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
            break;
          }
        }
      }
      else
      {
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
        break;
      }

      if (!is_not_hex)
      {
       cmd_storage->command_data.otwc_data.request_descr.msg_id = strtol(data_str, NULL, 16);
      }
      
      data_idx++;
      // set response msg ID data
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

      is_not_hex = false;
      if (i > 0)
      {
        for (size_t i = 0; i < strlen(data_str); i++)
        {
          if(0 == isxdigit(data_str[i]))
          {
            cmd_storage->command_data.otwc_data.response_id = CAN_1_ID_END + 1;
            is_not_hex = true;
            cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
            break;
          }
          
        }
      }
      else
      {
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
        break;
      }

      if (!is_not_hex)
      {
       cmd_storage->command_data.otwc_data.response_id = strtol(data_str, NULL, 16);
      }
      
      data_idx++;

      //set payload length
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
      if (isNumeric(data_str) && (i > 0))
      {
        cmd_storage->command_data.otwc_data.request_descr.msg_len = atoi(data_str);
      }
      else
      {
        cmd_storage->command_data.otwc_data.request_descr.msg_len = CAN_MAX_DATA_LEN + 1;
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
      }
      data_idx++;

      //set payload
      if (cmd_storage->command_data.otwc_data.request_descr.msg_len <= CAN_MAX_DATA_LEN)
      {
        for (size_t i = 0; i < cmd_storage->command_data.otwc_data.request_descr.msg_len; i++)
        { // fill can payload
          size_t k = 0;
          memset(data_str, 0, sizeof(data_str));
          find_cnt = 0;
          for (; command_string->command_data[data_idx] != AWS_DATA_MSG_ARG_DELIMITER; data_idx++)
          {
            data_str[k++] = command_string->command_data[data_idx];
            find_cnt ++;
            if (find_cnt >= AWS_DATA_MAX_FIND_SEPARATOR_SIZE)
            {
              status = RV_FAILURE;
              break;
            }
          }

          if (k > 0)
          {
            is_not_hex = false;
            for (size_t j = 0; j < strlen(data_str); j++)
            {
              if(0 == isxdigit(data_str[j]))
              {
                is_not_hex = true;
                cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
                break;
              }   
            }

            if (!is_not_hex)
            {
              cmd_storage->command_data.otwc_data.request_descr.msg_data[i] = strtol(data_str, NULL, 16);
              data_idx ++;
            }

          }
          else
          {
            cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
            break;
          }
        }
      }
      else
      { // CAN payload len not valid
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
        break;
      }

      // get check response state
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
        if ((atoi(data_str) <= 1) && (atoi(data_str) >= 0))
        {
          cmd_storage->command_data.otwc_data.check_response = atoi(data_str);
        }
        else
        {
          cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
          status = RV_SUCCESS;
          return status;
        }
      }
      else
      {
        cmd_storage->command_data.otwc_data.is_init = OTWC_SLOT_NOT_INIT;
        status = RV_SUCCESS;
        return status;
      }
      
      break;

    default:
      break;
  }

  return status;
}

RV_t cmd_set_device_id_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  status = set_device_id(cmd_storage->command_data.device_id);
  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }
  
  return status;
}

RV_t cmd_get_device_id_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  uint16_t dev_id = 0;

  get_device_id(&dev_id);
  sprintf(response, CMD_PARSER_DEVICE_GET_ID_RESP, dev_id, CMD_PARSER_DEVICE_RESP_OK);
  status = RV_SUCCESS;

  return status;
}

RV_t cmd_set_gps_freq_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  status = set_gps_freq(cmd_storage->command_data.gps_freq);

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }
  
  return status;
}

RV_t cmd_get_gps_freq_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  uint32_t gps_freq = 0;

  get_gps_freq(&gps_freq);
  sprintf(response, CMD_PARSER_DEVICE_GET_GPS_FREQ_RESP, (gps_freq / 1000), CMD_PARSER_DEVICE_RESP_OK);
  status = RV_SUCCESS;

  return status;
}

RV_t cmd_set_can_speed_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  status = can_set_speed(cmd_storage->command_data.can_setting);

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }
  return status;
}

RV_t cmd_get_can_speed_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  uint32_t gps_freq = 0;

  if ((cmd_storage->command_data.can_setting.can_id < CAN_MAX_VAL) 
    && (cmd_storage->command_data.can_setting.can_id > CAN_UNDEF) )
  {
    status = can_get_speed(&cmd_storage->command_data.can_setting);

    if (RV_SUCCESS == status)
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_CAN_SPEED_RESP,  (uint16_t)cmd_storage->command_data.can_setting.can_id, 
                                                                  cmd_storage->command_data.can_setting.can_speed,
                                                                  CMD_PARSER_DEVICE_RESP_OK);
    }
    else
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_CAN_SPEED_RESP,  (uint16_t)cmd_storage->command_data.can_setting.can_id, 
                                                                  cmd_storage->command_data.can_setting.can_speed,
                                                                  CMD_PARSER_DEVICE_RESP_ERR);
    }
  }
  else if (CAN_MAX_VAL == cmd_storage->command_data.can_setting.can_id)
  {
    for (size_t i = CAN_1; i < CAN_MAX_VAL; i++)
    {
      cmd_storage->command_data.can_setting.can_id = i;

      status = can_get_speed(&cmd_storage->command_data.can_setting);

      uint16_t len = strlen(response);

      if (RV_SUCCESS == status)
      {
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_CAN_SPEED_RESP,  (uint16_t)cmd_storage->command_data.can_setting.can_id,
                                                                    cmd_storage->command_data.can_setting.can_speed,
                                                                    CMD_PARSER_DEVICE_RESP_OK);
      }
      else
      {
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len ,CMD_PARSER_DEVICE_GET_CAN_SPEED_RESP,  (uint16_t)cmd_storage->command_data.can_setting.can_id,
                                                                    cmd_storage->command_data.can_setting.can_speed,
                                                                    CMD_PARSER_DEVICE_RESP_ERR);
      }
    }
  }
  else
  {
    sprintf(response, "%s%s", cmd_storage->command_in_str,
                              CMD_PARSER_DEVICE_RESP_ERR);
  }
  
  return status;
}

RV_t cmd_set_rapid_mode_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  status = drs_set_rapid_mode(cmd_storage->command_data.rm_data);

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_get_rapid_mode_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  uint32_t gps_freq = 0;

  status = drs_get_rapid_mode(&cmd_storage->command_data.rm_data);

  if (RV_SUCCESS == status)
  {
    sprintf(response, CMD_PARSER_DEVICE_GET_RAPID_MODE_RESP,  (uint16_t)cmd_storage->command_data.rm_data.rapid_mode_freq , 
                                                              (uint16_t)cmd_storage->command_data.rm_data.rapid_mode_timeout ,
                                                              CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    sprintf(response, CMD_PARSER_DEVICE_GET_RAPID_MODE_RESP,  (uint16_t)cmd_storage->command_data.rm_data.rapid_mode_freq , 
                                                              (uint16_t)cmd_storage->command_data.rm_data.rapid_mode_timeout,
                                                              CMD_PARSER_DEVICE_RESP_ERR);  
  }  

  return status;
}

RV_t cmd_set_can_slot_setting_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  status = can_ctrl_set_settings_to_slot_for_number(cmd_storage->command_data.can_slot_setting.dr_id, cmd_storage->command_data.can_slot_setting);

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_get_can_slot_setting_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  if (cmd_storage->command_data.can_slot_setting.dr_id < CAN_CTRL_SLOT_LENGH)
  {

    status = can_ctrl_get_settings_from_slot(cmd_storage->command_data.can_slot_setting.dr_id, &cmd_storage->command_data.can_slot_setting);

    if (RV_SUCCESS == status)
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_CAN_SLOT_RESP,  (uint16_t)cmd_storage->command_data.can_slot_setting.dr_id, 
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
      sprintf(response, CMD_PARSER_DEVICE_GET_CAN_SLOT_RESP,  (uint16_t)cmd_storage->command_data.can_slot_setting.dr_id, 
                                                              (can_number_t)cmd_storage->command_data.can_slot_setting.can_id, 
                                                              cmd_storage->command_data.can_slot_setting.msg_id, 
                                                              cmd_storage->command_data.can_slot_setting.start_bit,
                                                              cmd_storage->command_data.can_slot_setting.stop_bit,
                                                              (can_ctrl_collection_type_t)cmd_storage->command_data.can_slot_setting.collection_type,
                                                              (uint16_t)cmd_storage->command_data.can_slot_setting.frequency_ms / 1000, 
                                                              CMD_PARSER_DEVICE_RESP_ERR);
    }
  }
  else if (CAN_CTRL_SLOT_LENGH == cmd_storage->command_data.can_slot_setting.dr_id)
  {
    for (size_t i = 0; i < CAN_CTRL_SLOT_LENGH; i++)
    {
      memset(&cmd_storage->command_data.can_slot_setting, 0, sizeof(cmd_storage->command_data.can_slot_setting));
      cmd_storage->command_data.can_slot_setting.dr_id = i;

      status = can_ctrl_get_settings_from_slot(cmd_storage->command_data.can_slot_setting.dr_id, &cmd_storage->command_data.can_slot_setting);

      if (CAN_CTRL_SLOT_INIT == cmd_storage->command_data.can_slot_setting.is_init)
      {
        uint16_t len = strlen(response);

        if (RV_SUCCESS == status)
        {
          snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_CAN_SLOT_RESP,  i, 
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
          snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_CAN_SLOT_RESP,  i, 
                                                                  (can_number_t)cmd_storage->command_data.can_slot_setting.can_id, 
                                                                  cmd_storage->command_data.can_slot_setting.msg_id, 
                                                                  cmd_storage->command_data.can_slot_setting.start_bit,
                                                                  cmd_storage->command_data.can_slot_setting.stop_bit,
                                                                  (can_ctrl_collection_type_t)cmd_storage->command_data.can_slot_setting.collection_type,
                                                                  (uint16_t)cmd_storage->command_data.can_slot_setting.frequency_ms / 1000, 
                                                                  CMD_PARSER_DEVICE_RESP_ERR);
        }
      }
    }
  }
  
  return status;
}

RV_t cmd_set_gpi_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  gpio_handler_data_t gpio_data = {0};

  gpio_data.pin_type = GPIO_PIN_WORK_AS_INPUT;
  gpio_data.timeout = cmd_storage->command_data.gpio.timeout * 1000;
  gpio_data.input_start_time = 0;
  gpio_data.io_pin = cmd_storage->command_data.gpio.io_pin;
  gpio_data.PinState = 0;
  gpio_data.gpio_bhwr = cmd_storage->command_data.gpio.gpio_bhwr;

  if (RV_SUCCESS == gpio_hndlr_data_input_validator(gpio_data))
  {
    status = set_data_to_gpio_queue(gpio_data);
  }

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_get_gpi_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  gpio_handler_data_t gpio_data = {0};

  if ((cmd_storage->command_data.gpio.io_pin != GPIO_IO_MAX_VAL)
    && ((cmd_storage->command_data.gpio.io_pin >= GPIO_IN_0) && (cmd_storage->command_data.gpio.io_pin <= GPIO_IN_3)))
  {
    gpio_data.io_pin = cmd_storage->command_data.gpio.io_pin;
    
    status = gpio_mngr_get_gpio_settings(&gpio_data);

    if (RV_SUCCESS == status)
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_GPI_RESP, cmd_storage->command_data.gpio.io_pin - (GPIO_OUT_3 + 1), 
                                                        gpio_data.gpio_bhwr,
                                                        gpio_data.timeout / 1000,
                                                        CMD_PARSER_DEVICE_RESP_OK);
    }
    else
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_GPI_RESP, cmd_storage->command_data.gpio.io_pin - (GPIO_OUT_3 + 1), 
                                                        gpio_data.gpio_bhwr,
                                                        gpio_data.timeout / 1000,
                                                        CMD_PARSER_DEVICE_RESP_ERR);
    }
  }
  else if (cmd_storage->command_data.gpio.io_pin == GPIO_IO_MAX_VAL)  
  {
    for (size_t i = GPIO_IN_0; i <= GPIO_IN_3; i++)
    {
      memset(&gpio_data, 0, sizeof(gpio_handler_data_t));
      uint16_t len = strlen(response);

      gpio_data.io_pin = i;
      status = gpio_mngr_get_gpio_settings(&gpio_data);

      if (RV_SUCCESS == status)
      {
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_GPI_RESP, gpio_data.io_pin - (GPIO_OUT_3 + 1), 
                                                          gpio_data.gpio_bhwr,
                                                          gpio_data.timeout / 1000,
                                                          CMD_PARSER_DEVICE_RESP_OK);
      }
      else
      {
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_GPI_RESP, gpio_data.io_pin - (GPIO_OUT_3 + 1), 
                                                          gpio_data.gpio_bhwr,
                                                          gpio_data.timeout / 1000,
                                                          CMD_PARSER_DEVICE_RESP_ERR);
      }      
    }
  }
  else
  {
    sprintf(response, "%s%s", cmd_storage->command_in_str, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_set_gpo_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  gpio_handler_data_t gpio_data = {0};

  gpio_data.pin_type = GPIO_PIN_WORK_AS_OUTPUT;
  gpio_data.timeout = cmd_storage->command_data.gpio.timeout * 1000;
  gpio_data.input_start_time = 0;
  gpio_data.io_pin = cmd_storage->command_data.gpio.io_pin;
  gpio_data.PinState = cmd_storage->command_data.gpio.PinState;
  gpio_data.gpio_bhwr = cmd_storage->command_data.gpio.gpio_bhwr;

  if (RV_SUCCESS == gpio_hndlr_data_output_validator(gpio_data))
  {
    status = set_data_to_gpio_queue(gpio_data);
  }

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_get_gpo_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  gpio_handler_data_t gpio_data = {0};

  if ((cmd_storage->command_data.gpio.io_pin != GPIO_IO_MAX_VAL)
      && ((cmd_storage->command_data.gpio.io_pin >= GPIO_OUT_0) && (cmd_storage->command_data.gpio.io_pin <= GPIO_OUT_3)))
  {
    gpio_data.io_pin = cmd_storage->command_data.gpio.io_pin;
    
    status = gpio_mngr_get_gpio_settings(&gpio_data);

    if (RV_SUCCESS == status)
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_GPO_RESP, cmd_storage->command_data.gpio.io_pin,
                                                        gpio_data.PinState,
                                                        gpio_data.gpio_bhwr,
                                                        gpio_data.timeout / 1000,
                                                        CMD_PARSER_DEVICE_RESP_OK);
    }
    else
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_GPO_RESP, cmd_storage->command_data.gpio.io_pin,
                                                        gpio_data.PinState,
                                                        gpio_data.gpio_bhwr,
                                                        gpio_data.timeout / 1000,
                                                        CMD_PARSER_DEVICE_RESP_ERR);
    }
  }
  else if (cmd_storage->command_data.gpio.io_pin == GPIO_IO_MAX_VAL)
  {
    for (size_t i = GPIO_OUT_0; i <= GPIO_OUT_3; i++)
    {
      uint16_t len = strlen(response);

      memset(&gpio_data, 0, sizeof(gpio_handler_data_t));
      gpio_data.io_pin = i;
      
      status = gpio_mngr_get_gpio_settings(&gpio_data);

      if (RV_SUCCESS == status)
      {
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_GPO_RESP, gpio_data.io_pin ,
                                                          gpio_data.PinState,
                                                          gpio_data.gpio_bhwr,
                                                          gpio_data.timeout / 1000,
                                                          CMD_PARSER_DEVICE_RESP_OK);
      }
      else
      {
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_GPO_RESP, gpio_data.io_pin ,
                                                          gpio_data.PinState,
                                                          gpio_data.gpio_bhwr,
                                                          gpio_data.timeout / 1000,
                                                          CMD_PARSER_DEVICE_RESP_ERR);
      }
    }
  }
  else
  {
    sprintf(response, "%s%s", cmd_storage->command_in_str, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_set_adc_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  gpio_handler_data_t gpio_data = {0};

  gpio_data.pin_type = GPIO_PIN_WORK_AS_ADC;
  gpio_data.gpio_bhwr = cmd_storage->command_data.gpio.gpio_bhwr;
  gpio_data.timeout = cmd_storage->command_data.gpio.timeout * 1000;
  gpio_data.input_start_time = 0;
  gpio_data.io_pin = cmd_storage->command_data.gpio.io_pin;
  gpio_data.PinState = 0;


  if (RV_SUCCESS == gpio_hndlr_data_adc_validator(gpio_data))
  {
    status = set_data_to_gpio_queue(gpio_data);
  }

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_get_adc_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  gpio_handler_data_t gpio_data = {0};

  if ((cmd_storage->command_data.gpio.io_pin != GPIO_IO_MAX_VAL)
    && ((cmd_storage->command_data.gpio.io_pin >= GPIO_ADC_0) && (cmd_storage->command_data.gpio.io_pin <= GPIO_ADC_3)))
  {
    gpio_data.io_pin = cmd_storage->command_data.gpio.io_pin;
    
    status = gpio_mngr_get_gpio_settings(&gpio_data);

    if (RV_SUCCESS == status)
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_ADC_RESP, cmd_storage->command_data.gpio.io_pin -  (GPIO_IN_3 + 1),
                                                        gpio_data.gpio_bhwr,
                                                        gpio_data.timeout / 1000,
                                                        CMD_PARSER_DEVICE_RESP_OK);
    }
    else
    {
      sprintf(response, CMD_PARSER_DEVICE_GET_ADC_RESP, cmd_storage->command_data.gpio.io_pin -  (GPIO_IN_3 + 1),
                                                        gpio_data.gpio_bhwr,
                                                        gpio_data.timeout / 1000,
                                                        CMD_PARSER_DEVICE_RESP_ERR);
    }
  } 
  else if (cmd_storage->command_data.gpio.io_pin == GPIO_IO_MAX_VAL)
  {
    for (size_t i = GPIO_ADC_0; i <= GPIO_ADC_3; i++)
    {
      uint16_t len = strlen(response);
      memset(&gpio_data, 0, sizeof(gpio_handler_data_t));
      gpio_data.io_pin = i;

      status = gpio_mngr_get_gpio_settings(&gpio_data);

      if (RV_SUCCESS == status)
      {
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_ADC_RESP,gpio_data.io_pin -  (GPIO_IN_3 + 1),
                                                          gpio_data.gpio_bhwr,
                                                          gpio_data.timeout / 1000,
                                                          CMD_PARSER_DEVICE_RESP_OK);
      }
      else
      {
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_ADC_RESP, gpio_data.io_pin -  (GPIO_IN_3 + 1),
                                                          gpio_data.gpio_bhwr,
                                                          gpio_data.timeout / 1000,
                                                          CMD_PARSER_DEVICE_RESP_ERR);
      }
    }
  }
  else
  {
    sprintf(response, "%s%s",cmd_storage->command_in_str, CMD_PARSER_DEVICE_RESP_ERR);
  }
  
  return status;
}

RV_t cmd_set_telemetry_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  strcat(response, cmd_storage->command_in_str);

  if ((cmd_storage->command_data.telemetry_conf.telemetry_collect_type < DRS_TELEMETRY_COLLECTION_COUNT)
    && (cmd_storage->command_data.telemetry_conf.telemetry_conf_data <= DRS_MAX_TELEMETRY_CONF_TIME))
  {
  
    status = flash_set_drs_collection_data(&cmd_storage->command_data.telemetry_conf);


    if (RV_SUCCESS == status)
    {
      strcat(response, CMD_PARSER_DEVICE_RESP_OK);
    }
    else
    {
      strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
    }
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }
  
  return status;
}

RV_t cmd_get_telemetry_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
 
  status = get_drs_collection_data(&cmd_storage->command_data.telemetry_conf);

  if (RV_SUCCESS == status)
  {
    sprintf(response, CMD_PARSER_DEVICE_GET_COLLECT_CONF_RESP,  cmd_storage->command_data.telemetry_conf.telemetry_collect_type,
                                                                cmd_storage->command_data.telemetry_conf.telemetry_conf_data,
                                                                CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    sprintf(response, CMD_PARSER_DEVICE_GET_COLLECT_CONF_RESP,  cmd_storage->command_data.telemetry_conf.telemetry_collect_type,
                                                                cmd_storage->command_data.telemetry_conf.telemetry_conf_data,
                                                                CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_set_otwc_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;

  if (OTWC_SLOT_INIT == cmd_storage->command_data.otwc_data.is_init)
  {
    status = otwc_set_settings_to_slot_for_number(cmd_storage->command_data.otwc_data.slot_id, cmd_storage->command_data.otwc_data);
  }

  strcat(response, cmd_storage->command_in_str);
  if (RV_SUCCESS == status)
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_OK);
  }
  else
  {
    strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
  }

  return status;
}

RV_t cmd_get_otwc_cb(aws_config_command_t *cmd_storage, uint8_t *response)
{
  RV_t status = RV_FAILURE;
  uint16_t len = 0;
  
  if (cmd_storage->command_data.otwc_data.is_init == OTWC_SLOT_INIT)
  {
    if (cmd_storage->command_data.otwc_data.slot_id < OTWC_CFG_LENGHT)
    {
      otwc_record_cfg_descr_t otwc_settings = OTWC_CFG_INIT;
      status = otwc_get_settings_from_slot(cmd_storage->command_data.otwc_data.slot_id, &otwc_settings);

      if (RV_SUCCESS == status)
      {
        sprintf(response, CMD_PARSER_DEVICE_GET_OTWC_RESP,otwc_settings.slot_id,
                                                          otwc_settings.request_descr.can_id,
                                                          otwc_settings.request_descr.msg_id,
                                                          otwc_settings.response_id,
                                                          otwc_settings.request_descr.msg_len
                                                          );
        len = 0;
        for (size_t i = 0; i < otwc_settings.request_descr.msg_len; i++)
        {
          len = strlen(response); 
          snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, "%X,",  otwc_settings.request_descr.msg_data[i]);
        }
        len = strlen(response); 
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, "%d,", otwc_settings.check_response);
        len = strlen(response); 
        snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, "%s", CMD_PARSER_DEVICE_RESP_OK);
      }
      else
      {
        strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
      }
    }

    else if (cmd_storage->command_data.otwc_data.slot_id == OTWC_CFG_LENGHT)
    { 
      uint16_t conf_cnt = 0;
      for (size_t i = 0; i < OTWC_CFG_LENGHT; i++)
      {
        otwc_record_cfg_descr_t otwc_settings = OTWC_CFG_INIT;
        status = otwc_get_settings_from_slot(i, &otwc_settings);
        if (RV_SUCCESS == status)
        {
          conf_cnt ++;
          len = strlen(response); 
          snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, CMD_PARSER_DEVICE_GET_OTWC_RESP,i,
                                                            otwc_settings.request_descr.can_id,
                                                            otwc_settings.request_descr.msg_id,
                                                            otwc_settings.response_id,
                                                            otwc_settings.request_descr.msg_len
                                                            );
          for (size_t i = 0; i < otwc_settings.request_descr.msg_len; i++)
          {
            len = strlen(response); 
            snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, "%X,",  otwc_settings.request_descr.msg_data[i]);
          }
          len = strlen(response); 
          snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, "%d,", otwc_settings.check_response);
          len = strlen(response); 
          snprintf(response + len, AWS_DATA_RESP_BUFF_LEN - len, "%s", CMD_PARSER_DEVICE_RESP_OK);
        }
      }
      if (conf_cnt == 0)
      {
        strcat(response, CMD_PARSER_DEVICE_RESP_ERR);
      }
      
    }
  }
  else
  {
	  sprintf(response, "%s%s",cmd_storage->command_in_str, CMD_PARSER_DEVICE_RESP_ERR);
  }
  return status;
}
