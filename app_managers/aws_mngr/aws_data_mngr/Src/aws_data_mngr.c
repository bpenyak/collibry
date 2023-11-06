#include <string.h>
#include <stdlib.h>
#include "aws_data_mngr.h"
#include "aws_conf_comm_parser.h"
#include "aws_exec_comm_parser.h"
#include "aws_mqtt_mngr.h"
#include "mem_helper.h"
#include "can_comm_otwc.h"

static void AwsDataMngrTaskHndlr(void *argument);
static RV_t aws_data_get_from_queue(void *msg_ptr);
static uint16_t get_number_for_start_addres(uint8_t *str, uint16_t index);
static RV_t aws_command_to_device_hndlr(aws_data_mngr_t *aws_dat);
static aws_data_msg_type_t get_msg_type(aws_data_mngr_t *msg);
static RV_t aws_command_str_cut(aws_data_mngr_t *aws_dat, aws_config_command_string_t *command_string);
static RV_t aws_command_parsing(aws_config_command_string_t *command_string, aws_config_command_t *command_storage);
static void init_subcommand_data_storage(void);
static RV_t aws_response_data_to_cloud(uint8_t *responce_data);
static RV_t aws_exec_command_hndlr(aws_data_mngr_t *aws_dat);

static uint8_t mqtt_comm_set_data_sub_topic[MQTT_TOPIC_MAX_LEN] = {0};
static uint8_t mqtt_comm_get_data_pub_topic[MQTT_TOPIC_MAX_LEN] = {0};
static uint8_t mqtt_comm_example_pub_topic_ptr[MQTT_TOPIC_MAX_LEN] = {0};
static uint8_t mqtt_telemetry_data_topic_ptr[MQTT_TOPIC_MAX_LEN] = {0};
static uint8_t mqtt_debug_logs_topic_ptr[MQTT_TOPIC_MAX_LEN] = {0};

/* Definitions for AwsDataTaskHandle */
const osThreadAttr_t AwsDataTask_attributes = {
  .name = AWS_DATA_MNGR_TASK_NAME,
  .stack_size = AWS_DATA_MNGR_TASK_STACK_SIZE,
  .priority = AWS_DATA_MNGR_TASK_PRIORITY,
};

osThreadId_t AwsDataTaskHandle;

/* Definitions for AwsDataMngrQueueHandle */
static QueueHandle_t xAwsDataQueue;                 
static StaticQueue_t xDataBuffer;

static __attribute__((section("sdram_block"))) uint8_t awsDataGetBuf[AWS_DATA_MNGR_QUEUE_LENGHT * sizeof(aws_data_mngr_t)];

static __attribute__((section("sdram_block"))) aws_config_command_t command_data_storage[AWS_DATA_COMMAND_STORAGE_MAX_SIZE] = {SET_COMMAND_STORAGE_TO_DEF};
static __attribute__((section("sdram_block"))) aws_config_command_string_t command_data_string[AWS_DATA_COMMAND_STORAGE_MAX_SIZE] = {SET_COMMAND_STRING_TO_DEF};
static __attribute__((section("sdram_block"))) aws_config_subcommand_data_t subcommand_data_storage[AWS_CONFIG_MAX_SIZE] = {SET_SUBCOMMAND_STRING_TO_DEF};
static __attribute__((section("sdram_block"))) uint8_t aws_get_command_data_buf[AWS_DATA_MAX_SIZE] = {0};

static uint8_t dbg_log_status = 0;
/*****************************************/

uint8_t* aws_get_mqtt_comm_set_data_sub_topic_ptr(void)
{
  return mqtt_comm_set_data_sub_topic;
}

static void init_comm_set_data_sub_topic_name(void)
{
  uint8_t temp_buff[MQTT_TOPIC_MAX_LEN] = {0};

  memcpy(temp_buff, MQTT_COMMAND_SET_DATA_SUBSCRIBE_TOPIC, strlen(MQTT_COMMAND_SET_DATA_SUBSCRIBE_TOPIC));
  memcpy(mqtt_comm_set_data_sub_topic, get_device_name_ptr(), strlen(get_device_name_ptr()));

  uint16_t counter = strlen(mqtt_comm_set_data_sub_topic);

  for (size_t i = 0; i < strlen(MQTT_COMMAND_SET_DATA_SUBSCRIBE_TOPIC); i++)
  {
    mqtt_comm_set_data_sub_topic[counter++] = temp_buff[i];
  }
  
}


uint8_t* aws_get_mqtt_comm_get_data_pub_topic_ptr(void)
{
  return mqtt_comm_get_data_pub_topic;
}

static void init_comm_get_data_pub_topic_name(void)
{
  uint8_t temp_buff[MQTT_TOPIC_MAX_LEN] = {0};

  memcpy(temp_buff, MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC, strlen(MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC));
  memcpy(mqtt_comm_get_data_pub_topic, get_device_name_ptr(), strlen(get_device_name_ptr()));

  uint16_t counter = strlen(mqtt_comm_get_data_pub_topic);

  for (size_t i = 0; i < strlen(MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC); i++)
  {
    mqtt_comm_get_data_pub_topic[counter++] = temp_buff[i];
  }
  
}

uint8_t* aws_get_mqtt_comm_example_pub_topic_ptr(void)
{
  return mqtt_comm_example_pub_topic_ptr;
}

static void init_comm_get_example_pub_topic_ptr(void)
{
  uint8_t temp_buff[MQTT_TOPIC_MAX_LEN] = {0};

  memcpy(temp_buff, MQTT_EXAMPLE_PUBLISH_TOPIC, strlen(MQTT_EXAMPLE_PUBLISH_TOPIC));
  memcpy(mqtt_comm_example_pub_topic_ptr, get_device_name_ptr(), strlen(get_device_name_ptr()));

  uint16_t counter = strlen(mqtt_comm_example_pub_topic_ptr);

  for (size_t i = 0; i < strlen(MQTT_EXAMPLE_PUBLISH_TOPIC); i++)
  {
    mqtt_comm_example_pub_topic_ptr[counter++] = temp_buff[i];
  }
}

uint8_t* aws_get_mqtt_telemetry_data_topic_ptr(void)
{
  return mqtt_telemetry_data_topic_ptr;
}

static void init_comm_telemetry_data_topic_ptr(void)
{
  uint8_t temp_buff[MQTT_TOPIC_MAX_LEN] = {0};

  memcpy(temp_buff, MQTT_TELEMETRY_DATA_TX_TOPIC, strlen(MQTT_TELEMETRY_DATA_TX_TOPIC));
  memcpy(mqtt_telemetry_data_topic_ptr, get_device_name_ptr(), strlen(get_device_name_ptr()));

  uint16_t counter = strlen(mqtt_telemetry_data_topic_ptr);

  for (size_t i = 0; i < strlen(MQTT_TELEMETRY_DATA_TX_TOPIC); i++)
  {
    mqtt_telemetry_data_topic_ptr[counter++] = temp_buff[i];
  }
}

uint8_t* aws_get_mqtt_debug_logs_topic_ptr(void)
{
  return mqtt_debug_logs_topic_ptr;
}

static void init_comm_debug_logs_topic_ptr(void)
{
  snprintf(mqtt_debug_logs_topic_ptr, MQTT_TOPIC_MAX_LEN, "%s%s", get_device_name_ptr(), MQTT_DEBUG_LOGS_TOPIC);
}

void topic_data_init(void)
{
  init_comm_set_data_sub_topic_name();
  init_comm_get_data_pub_topic_name();
  init_comm_get_example_pub_topic_ptr();
  init_comm_telemetry_data_topic_ptr();
  init_comm_debug_logs_topic_ptr();
}

void aws_data_mngr_dbg_lod_stat_set(uint8_t status)
{
  dbg_log_status = status;
}

uint8_t aws_data_mngr_dbg_lod_stat_get(void)
{
  return dbg_log_status;
}


RV_t aws_data_mngr_init(void)
{ 
  RV_t status = RV_FAILURE;
  static bool is_init = false;
  do
  {
    if (is_init)
    {
      break;
    }
    
    is_init = true;
    init_subcommand_data_storage();
    
    AwsDataTaskHandle = osThreadNew(AwsDataMngrTaskHndlr, NULL, &AwsDataTask_attributes);
    xAwsDataQueue = xQueueCreateStatic(AWS_DATA_MNGR_QUEUE_LENGHT, sizeof(aws_data_mngr_t), awsDataGetBuf, &xDataBuffer);

    if ((NULL == xAwsDataQueue) 
      ||(NULL == AwsDataTaskHandle))
    {
      status = RV_FAILURE;
    }
    else
    {
      status = RV_SUCCESS;
    }
  } while (0);

  #ifdef AWS_DATA_MNGR_LOG_ENABLE
  DBG_LOG(CAN_CTRL_MODULE, "CAN Control init completed");
  #endif

  return status;
}

RV_t aws_data_mngr_deinit(void)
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
    vTaskDelete(AwsDataTaskHandle);
    status = RV_SUCCESS;

  } while (0);
   
  return status;
}

RV_t aws_data_set_to_queue(aws_data_mngr_t aws_data)
{
  RV_t status;
  status = set_msg_to_queue((osMessageQueueId_t)xAwsDataQueue, &aws_data, AWS_DATA_QUEUE_MSG_PRIOR, AWS_DATA_TX_QUEUE_MSG_TIMEOUT);
  return status;
}

RV_t aws_data_mngr_check_topic_name(const uint8_t *data)
{
  RV_t status = RV_FAILURE;

  //if (NULL != strstr(data, MQTT_COMMAND_SET_DATA_SUBSCRIBE_TOPIC))
  if (NULL != strstr(data, aws_get_mqtt_comm_set_data_sub_topic_ptr()))
  {
    status = RV_SUCCESS;
  }
  return status;
}

RV_t aws_data_mngr_check_msg_integrity(aws_data_mngr_t *msg)
{
  RV_t status = RV_FAILURE;

  if ((NULL != strstr(msg->payload, AWS_DATA_MSG_START_STR))
    &&(NULL != strstr(msg->payload, AWS_DATA_MSG_END_STR)))
  {
    status = RV_SUCCESS;
  }
  
  return status;
}

uint8_t* aws_get_subcommand_str(aws_config_command_module_t command_module)
{
  return subcommand_data_storage[command_module].subcommand_in_str;
} 

static void init_subcommand_data_storage(void)
{
  for (size_t i = 0; i < AWS_CONFIG_MAX_SIZE; i++)
  {
    memset(&subcommand_data_storage[i], 0, sizeof(aws_config_subcommand_data_t));
  }
  
  subcommand_data_storage[AWS_CONFIG_DATA_RECORD].command_module = AWS_CONFIG_DATA_RECORD;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_DATA_RECORD].subcommand_in_str, "DR", strlen("DR"));

  subcommand_data_storage[AWS_CONFIG_DEVICE_ID].command_module = AWS_CONFIG_DEVICE_ID;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_DEVICE_ID].subcommand_in_str, "DID", strlen("DID"));

  subcommand_data_storage[AWS_CONFIG_CAN_BITRATE].command_module = AWS_CONFIG_CAN_BITRATE;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_CAN_BITRATE].subcommand_in_str, "SET.CAN", strlen("SET.CAN"));

  subcommand_data_storage[AWS_CONFIG_GET_CAN_BITRATE].command_module = AWS_CONFIG_GET_CAN_BITRATE;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_GET_CAN_BITRATE].subcommand_in_str, "GET.CAN", strlen("GET.CAN"));

  subcommand_data_storage[AWS_CONFIG_GPS_FREQ].command_module = AWS_CONFIG_GPS_FREQ;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_GPS_FREQ].subcommand_in_str, "GPS", strlen("GPS"));

  subcommand_data_storage[AWS_CONFIG_GPI].command_module = AWS_CONFIG_GPI;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_GPI].subcommand_in_str, "GPI", strlen("GPI"));

  subcommand_data_storage[AWS_CONFIG_GPO].command_module = AWS_CONFIG_GPO;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_GPO].subcommand_in_str, "GPO", strlen("GPO"));

  subcommand_data_storage[AWS_CONFIG_ADC].command_module = AWS_CONFIG_ADC;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_ADC].subcommand_in_str, "ADC", strlen("ADC"));

  subcommand_data_storage[AWS_CONFIG_TELEMETRY].command_module = AWS_CONFIG_TELEMETRY;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_TELEMETRY].subcommand_in_str, "TM", strlen("TM"));

  subcommand_data_storage[AWS_CONFIG_RAPID_MODE].command_module = AWS_CONFIG_RAPID_MODE;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_RAPID_MODE].subcommand_in_str, "RM.CONFIG", strlen("RM.CONFIG"));

  subcommand_data_storage[AWS_SET_SMS_MSG].command_module = AWS_SET_SMS_MSG;
  sdrammemcpy(subcommand_data_storage[AWS_SET_SMS_MSG].subcommand_in_str, "SMS", strlen("SMS"));

  subcommand_data_storage[AWS_SET_CAN_MSG].command_module = AWS_SET_CAN_MSG;
  sdrammemcpy(subcommand_data_storage[AWS_SET_CAN_MSG].subcommand_in_str, "SEND.CAN", strlen("SEND.CAN"));

  subcommand_data_storage[AWS_SET_DBG_LOG].command_module = AWS_SET_DBG_LOG;
  sdrammemcpy(subcommand_data_storage[AWS_SET_DBG_LOG].subcommand_in_str, "LOG", strlen("LOG"));

  subcommand_data_storage[AWS_SEND_OTWC_MSG].command_module = AWS_SEND_OTWC_MSG;
  sdrammemcpy(subcommand_data_storage[AWS_SEND_OTWC_MSG].subcommand_in_str, "SEND.OTWC", strlen("SEND.OTWC"));

  subcommand_data_storage[AWS_ENABLE_RAPID_MODE].command_module = AWS_ENABLE_RAPID_MODE;
  sdrammemcpy(subcommand_data_storage[AWS_ENABLE_RAPID_MODE].subcommand_in_str, "RM.STATE", strlen("RM.STATE"));

  subcommand_data_storage[AWS_CONFIG_OTWC_DATA].command_module = AWS_CONFIG_OTWC_DATA;
  sdrammemcpy(subcommand_data_storage[AWS_CONFIG_OTWC_DATA].subcommand_in_str, "OTWC", strlen("OTWC"));
  
}

static RV_t aws_data_get_from_queue(void *msg_ptr)
{
  RV_t status;
  assert_param(msg_ptr);

	status = osMessageQueueGet((osMessageQueueId_t)xAwsDataQueue, msg_ptr, 0, AWS_DATA_TX_QUEUE_MSG_TIMEOUT);
  return status;
}

uint16_t get_start_index_substr_in_str(uint8_t *str, uint8_t *substr)
{
  uint32_t start_str_addr = 0;
  uint32_t start_sub_str_addr = 0;
  uint16_t index = 0;

  start_str_addr = (uint32_t)str;
  start_sub_str_addr = (uint32_t)strstr(str, substr);

  if (start_sub_str_addr >= start_str_addr)
  {
    index = start_sub_str_addr - start_str_addr;
  }

  return index;
}

static uint16_t get_number_for_start_addres(uint8_t *str, uint16_t index)
{
  uint16_t temp_index = 0;
  uint16_t digit = 0;
  char number[3] = {0};

  temp_index = index;
  for (size_t i = 0; str[temp_index] != AWS_DATA_MSG_STR_TERMINATOR; i++)
  {
    number[i] =  str[temp_index];
    temp_index++;
  }
  digit = atoi(number);
  return digit;
}

static aws_data_msg_type_t get_msg_type(aws_data_mngr_t *msg)
{
  aws_data_msg_type_t msg_type = AWS_DATA_MSG_TYPE_MAX_SIZE;
  
  uint16_t index = 0;

  index = get_start_index_substr_in_str(msg->payload, AWS_DATA_MSG_TYPE_STR);

  if (index >=0)
  {
    index += strlen(AWS_DATA_MSG_TYPE_STR);
    msg_type = (aws_data_msg_type_t)get_number_for_start_addres(msg->payload, index);
  }
  return msg_type;
}

static RV_t aws_command_str_cut(aws_data_mngr_t *aws_dat, aws_config_command_string_t *command_string)
{
  RV_t status = RV_SUCCESS;
  uint16_t comm_start_idx = 0;
  uint16_t comm_end_idx   = 0;
  uint16_t command_data_string_idx = 0;
  uint16_t find_cnt = 0;

  // clear command_string data
  for (size_t i = 0; i < AWS_DATA_COMMAND_STORAGE_MAX_SIZE; i++)
  {
    memset(&command_string[i].command_data, 0, sizeof(command_string[i].command_data)); 
    command_string[i].is_init = false;
  }
  
  comm_start_idx = get_start_index_substr_in_str(aws_dat->payload, AWS_DATA_MSG_TYPE_STR);
  comm_start_idx += strlen(AWS_DATA_MSG_TYPE_STR);
  //skip dummy symbols
  for (; aws_dat->payload[comm_start_idx] != AWS_DATA_MSG_STR_TERMINATOR;)
  {
    comm_start_idx++;
    find_cnt ++;
    if (find_cnt >= AWS_DATA_COMMAND_MAX_SIZE)
    {
      status = RV_FAILURE;
      break;
    }
  }
  comm_start_idx += strlen(AWS_DATA_MSG_STR_END);
  comm_end_idx =  get_start_index_substr_in_str(aws_dat->payload, AWS_DATA_MSG_END_STR);
  comm_end_idx -= strlen(AWS_DATA_MSG_STR_END);

  if (comm_end_idx > comm_start_idx) // stupid check for empty command data.
  {   
    for (size_t i = 0; command_string[i].is_init != false; i++)
    {
      memset(command_string[i].command_data, 0, AWS_DATA_COMMAND_MAX_SIZE); 
      command_string[i].is_init = false;
    }

    // cutting data string to command peaces
    for (; comm_start_idx < comm_end_idx; )
    {
      // fill the command data string_table
      size_t i = 0;
      find_cnt = 0;
      for (; aws_dat->payload[comm_start_idx] != AWS_DATA_MSG_STR_TERMINATOR; i++)
      {
        command_string[command_data_string_idx].command_data[i] = aws_dat->payload[comm_start_idx];
        comm_start_idx ++;
        find_cnt ++;
        if (find_cnt >= AWS_DATA_COMMAND_MAX_SIZE)
        {
          status = RV_FAILURE;
          break;
        }
      }
      //set ";" - for ending string 
      command_string[command_data_string_idx].command_data[i] = aws_dat->payload[comm_start_idx];
      // go to next command
      command_string[command_data_string_idx].is_init = true;
      comm_start_idx += strlen(AWS_DATA_MSG_STR_END);
      command_data_string_idx ++; 
    }
    
  }
  return status;
}

static RV_t parsing_command_arg(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage)
{
  RV_t status = RV_FAILURE;
    // parsing command arg
  switch (cmd_storage->command_module)
  {
  case AWS_CONFIG_DATA_RECORD:
      status = cmd_parse_data_record(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_can_slot_setting_cb;
    	cmd_storage->data_get_cb = cmd_get_can_slot_setting_cb;
    break;

  case AWS_CONFIG_DEVICE_ID:
      status = cmd_parse_device_id(command_string, cmd_storage);
    	cmd_storage->data_set_cb = cmd_set_device_id_cb;
    	cmd_storage->data_get_cb = cmd_get_device_id_cb;
    break;   

  case AWS_CONFIG_CAN_BITRATE:
      status = cmd_parse_can_bitrate(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_can_speed_cb;
    	cmd_storage->data_get_cb = cmd_get_can_speed_cb;
    break;   

  case AWS_CONFIG_GET_CAN_BITRATE:
      status = cmd_parse_can_bitrate(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_can_speed_cb;
    	cmd_storage->data_get_cb = cmd_get_can_speed_cb;
    break; 

  case AWS_CONFIG_GPS_FREQ:
      status = cmd_parse_gps_freq(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_gps_freq_cb;
    	cmd_storage->data_get_cb = cmd_get_gps_freq_cb;
    break;  

  case AWS_CONFIG_GPI:
      status = cmd_parse_gpi(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_gpi_cb;
    	cmd_storage->data_get_cb = cmd_get_gpi_cb;
    break;  

  case AWS_CONFIG_GPO:
      status = cmd_parse_gpo(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_gpo_cb;
    	cmd_storage->data_get_cb = cmd_get_gpo_cb;
    break;  

  case AWS_CONFIG_ADC:
      status = cmd_parse_adc(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_adc_cb;
    	cmd_storage->data_get_cb = cmd_get_adc_cb;
    break; 

  case AWS_CONFIG_TELEMETRY:
      status = cmd_parse_telemetry(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_telemetry_cb;
    	cmd_storage->data_get_cb = cmd_get_telemetry_cb;
    break; 

  case AWS_CONFIG_RAPID_MODE:
      status = cmd_parse_rapid_mode(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_rapid_mode_cb;
    	cmd_storage->data_get_cb = cmd_get_rapid_mode_cb;
    break; 

  case AWS_CONFIG_OTWC_DATA:
      status = cmd_parse_otwc_data(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_otwc_cb;
    	cmd_storage->data_get_cb = cmd_get_otwc_cb;
    break; 
///// set command
  case AWS_SET_SMS_MSG:
      status = cmd_parse_set_sms_msg(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_sms_msg_cb;
    	cmd_storage->data_get_cb = cmd_get_sms_msg_cb;
    break; 

  case AWS_SET_CAN_MSG:
      status = cmd_parse_set_can_msg(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_can_msg_cb;
    	cmd_storage->data_get_cb = cmd_get_can_msg_cb;
    break; 

  case AWS_SET_DBG_LOG:
      status = cmd_parse_set_dbg_log(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_dbg_log_cb;
    	cmd_storage->data_get_cb = cmd_get_dbg_log_cb;
    break; 

  case AWS_ENABLE_RAPID_MODE:
      status = cmd_parse_enable_rm(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_set_rm_msg_cb;
        cmd_storage->data_get_cb = cmd_get_rm_msg_cb;
    break;

  case AWS_SEND_OTWC_MSG:
      status = cmd_parse_send_otwc_msg(command_string, cmd_storage);
      cmd_storage->data_set_cb = cmd_send_otwc_msg_cb;
    	cmd_storage->data_get_cb = cmd_resp_otwc_msg_cb;
    break; 

  default:
    break;
  }

  sdrammemcpy(cmd_storage->command_in_str, command_string->command_data, strlen(command_string->command_data));

  return status;
}

RV_t check_command_integrity(uint8_t *command_string, uint8_t *subcommand_string)
{
  RV_t status = RV_FAILURE;
  uint32_t addres_substr = 0;

  addres_substr = (uint32_t)strstr(command_string, subcommand_string);
  addres_substr += strlen(subcommand_string);
  addres_substr++;

  if (command_string[addres_substr] != '.')
  {
    status = RV_SUCCESS;
  }
  return status;
}

static RV_t aws_command_parsing(aws_config_command_string_t *command_string, aws_config_command_t *command_storage)
{
  RV_t status = RV_FAILURE;
  // clear command storage
  for (size_t i = 0; i < AWS_DATA_COMMAND_STORAGE_MAX_SIZE; i++)
  {
    command_storage[i].command_type = AWS_COMMANG_MAX_TYPE_SIZE;
    command_storage[i].command_module = AWS_CONFIG_MAX_SIZE;  
    memset(&command_storage[i].command_data, 0, sizeof(command_storage[i].command_data));    
    memset(&command_storage[i].command_in_str, 0, sizeof(command_storage[i].command_in_str));               
    command_storage[i].is_init = false;                                
  }

  for (size_t i = 0; command_string[i].is_init == true; i++)
  {
    // definition GET/SET command type
    if (NULL != strstr(command_string[i].command_data, AWS_DATA_COMMAND_GET))
    {
      command_storage[i].command_type = AWS_COMMAND_TYPE_GET;
    }
    else if (NULL != strstr(command_string[i].command_data, AWS_DATA_COMMAND_SET))
    {
      command_storage[i].command_type = AWS_COMMAND_TYPE_SET;
    }

    // definition command module
    for (size_t j = 0; j < AWS_CONFIG_MAX_SIZE; j++)
    {
      if (NULL != strstr(command_string[i].command_data, subcommand_data_storage[j].subcommand_in_str))
      {
        // if (check_command_integrity(command_string[i].command_data, subcommand_data_storage[j].subcommand_in_str))
        // {
          command_storage[i].command_module = subcommand_data_storage[j].command_module;
          status = parsing_command_arg(&command_string[i],&command_storage[i]);
          if (RV_SUCCESS == status)
          {
            command_storage[i].is_init = true;
          }
          break;
        // }
      }
    } 
  }
  return status;
}

static RV_t aws_exec_command_parsing(aws_config_command_string_t *command_string, aws_config_command_t *command_storage)
{
  RV_t status = RV_FAILURE;
  // clear command storage
  for (size_t i = 0; i < AWS_DATA_COMMAND_STORAGE_MAX_SIZE; i++)
  {
    command_storage[i].command_type = AWS_COMMANG_MAX_TYPE_SIZE;
    command_storage[i].command_module = AWS_CONFIG_MAX_SIZE;  
    memset(&command_storage[i].command_data, 0, sizeof(command_storage[i].command_data));    
    memset(&command_storage[i].command_in_str, 0, sizeof(command_storage[i].command_in_str));               
    command_storage[i].is_init = false;                                
  }

  for (size_t i = 0; command_string[i].is_init == true; i++)
  {
    // definition command module
    for (size_t j = 0; j < AWS_CONFIG_MAX_SIZE; j++)
    {
      if (NULL != strstr(command_string[i].command_data, subcommand_data_storage[j].subcommand_in_str))
      {
        command_storage[i].command_module = subcommand_data_storage[j].command_module;
        command_storage[i].command_type = AWS_COMMAND_TYPE_SET;
        status = parsing_command_arg(&command_string[i],&command_storage[i]);
        if (RV_SUCCESS == status)
        {
          command_storage[i].is_init = true;
        }
        break;
      }
    } 
  }
  return status;
}

static RV_t aws_response_data_to_cloud(uint8_t *responce_data)
{
  RV_t status = RV_FAILURE;
  aws_data_mngr_t aws_data = {0};

  // sdrammemcpy(aws_data.topic_name, MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC, strlen(MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC));
  sdrammemcpy(aws_data.topic_name, aws_get_mqtt_comm_get_data_pub_topic_ptr(), strlen(aws_get_mqtt_comm_get_data_pub_topic_ptr()));
  // aws_data.topic_name_length = strlen(MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC);
  aws_data.topic_name_length = strlen(aws_get_mqtt_comm_get_data_pub_topic_ptr());
  sdrammemcpy(aws_data.payload, responce_data, strlen(responce_data));
  aws_data.payload_length = strlen(responce_data);

  status = aws_data_set_to_queue(aws_data);

  return status;
}

RV_t aws_response_data_to_otwc_topic(uint8_t *responce_data)
{
  RV_t status = RV_FAILURE;
  aws_data_mngr_t aws_data = {0};

  // sdrammemcpy(aws_data.topic_name, MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC, strlen(MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC));
  sdrammemcpy(aws_data.topic_name, aws_get_mqtt_comm_get_data_pub_topic_ptr(), strlen(aws_get_mqtt_comm_get_data_pub_topic_ptr()));
  // aws_data.topic_name_length = strlen(MQTT_COMMAND_GET_DATA_PUBLISH_TOPIC);
  aws_data.topic_name_length = strlen(aws_get_mqtt_comm_get_data_pub_topic_ptr());
  sdrammemcpy(aws_data.payload, responce_data, strlen(responce_data));
  aws_data.payload_length = strlen(responce_data);

  status = aws_data_set_to_queue(aws_data);

  return status;
}

static RV_t aws_command_execution(aws_config_command_t *command_storage)
{
  RV_t status = RV_FAILURE;
  uint8_t data_buff[AWS_DATA_RESP_BUFF_LEN] = {0};
  bool response_permission = false;

  // clear get command buffer
  memset(aws_get_command_data_buf, 0, sizeof(aws_get_command_data_buf));
  // set response msg header 
  snprintf(aws_get_command_data_buf, sizeof(aws_get_command_data_buf), AWS_DATA_COMMAND_GET_START_STR);
  //fill bufer the data fro get command

  /* handling SET command */
  for (size_t i = 0; i < AWS_DATA_COMMAND_STORAGE_MAX_SIZE; i++)
  {
    if (true == command_storage[i].is_init)
    {
      if (AWS_COMMAND_TYPE_SET == command_storage[i].command_type)
      {
        response_permission = true; // if we have SET command - set responce permission
        command_storage[i].data_set_cb( &command_storage[i], data_buff);
        strcat(aws_get_command_data_buf, data_buff);
        memset(data_buff, 0, sizeof(data_buff));  // cleare temp buffer
      }
    }
  }

  /* handling GET command after set command */
  for (size_t i = 0; i < AWS_DATA_COMMAND_STORAGE_MAX_SIZE; i++)
  {
    if (true == command_storage[i].is_init)
    {
      if (AWS_COMMAND_TYPE_GET == command_storage[i].command_type)
      {
        response_permission = true; // if we have GET command - set responce permission
        command_storage[i].data_get_cb( &command_storage[i], data_buff);
        strcat(aws_get_command_data_buf, data_buff);
        memset(data_buff, 0, sizeof(data_buff));  // cleare temp buffer
      }
    }
  }

  // set response msg tail
  uint32_t address = strlen(aws_get_command_data_buf);
  const uint8_t *end_string = AWS_DATA_COMMAND_GET_END_STR;
  for (size_t i = 0; i < strlen(end_string); i++)
  {
    aws_get_command_data_buf[address] =  end_string[i];
    address ++;
  }
  
  
  if (true == response_permission)
  {
    aws_response_data_to_cloud(aws_get_command_data_buf);
  }
  return status;
}

static RV_t aws_command_to_device_hndlr(aws_data_mngr_t *aws_dat)
{
  RV_t status = RV_FAILURE;
  status = aws_command_str_cut(aws_dat, command_data_string);

  if (RV_SUCCESS == status)
  {
    aws_command_parsing(command_data_string, command_data_storage);
    aws_command_execution(command_data_storage);
    if (RV_SUCCESS == status)
    {
      //TODO: send ok to cloud
    }
    else
    {
      //TODO: send error to cloud
    }    
  }
  
  return status;
}

static RV_t aws_command_from_device_hndlr(aws_data_mngr_t *aws_dat)
{
  RV_t status = RV_FAILURE;

  mqtt_send_data(aws_dat->topic_name, aws_dat->topic_name_length, aws_dat->payload, aws_dat->payload_length);

  return status;
}

static RV_t aws_exec_command_execution(aws_config_command_t *command_storage)
{
  RV_t status = RV_FAILURE;
  uint8_t data_buff[AWS_DATA_RESP_BUFF_LEN] = {0};
  bool response_permission = false;

  // clear get command buffer
  memset(aws_get_command_data_buf, 0, sizeof(aws_get_command_data_buf));
  // set response msg header 
  snprintf(aws_get_command_data_buf, sizeof(aws_get_command_data_buf), AWS_DATA_COMMAND_GET_START_STR);
  //fill bufer the data fro get command

  /* handling SET command */
  for (size_t i = 0; i < AWS_DATA_COMMAND_STORAGE_MAX_SIZE; i++)
  {
    if (true == command_storage[i].is_init)
    {
        response_permission = true; // if we have SET command - set responce permission
        command_storage[i].data_set_cb( &command_storage[i], data_buff);
        strcat(aws_get_command_data_buf, data_buff);
        memset(data_buff, 0, sizeof(data_buff));  // cleare temp buffer
    }
  }

  // set response msg tail
  uint32_t address = strlen(aws_get_command_data_buf);
  const uint8_t *end_string = AWS_DATA_COMMAND_GET_END_STR;
  for (size_t i = 0; i < strlen(end_string); i++)
  {
    aws_get_command_data_buf[address] =  end_string[i];
    address ++;
  }
  
  if (true == response_permission)
  {
    aws_response_data_to_cloud(aws_get_command_data_buf);
  }
  return status;
}

static RV_t aws_exec_command_hndlr(aws_data_mngr_t *aws_dat)
{
  RV_t status = RV_FAILURE;
  status = aws_command_str_cut(aws_dat, command_data_string);

  if (RV_SUCCESS == status)
  {
    aws_exec_command_parsing(command_data_string, command_data_storage);
    aws_exec_command_execution(command_data_storage);
    if (RV_SUCCESS == status)
    {
      //TODO: send ok to claud
    }
    else
    {
      //TODO: send error to claud
    }    
  }
  
  return status;
}

static RV_t aws_data_hndlr(aws_data_mngr_t *aws_data)
{
  RV_t status = RV_FAILURE;
  aws_data_msg_type_t msg_type = AWS_DATA_MSG_TYPE_MAX_SIZE;

  msg_type = get_msg_type(aws_data);

  switch (msg_type)
  {
  case AWS_TELEMETRY_DATA:
    /* code */
    break;

  case AWS_COMMAND_TO_DEVICE:
    aws_command_to_device_hndlr(aws_data);
    break;  

  case AWS_COMMAND_RESPONCE:
    aws_command_from_device_hndlr(aws_data);
    break;  

  case AWS_COMMAND_EXECUTION:
    aws_exec_command_hndlr(aws_data);
    break;  

  case AWS_DEVICE_SYS_STATUS:
    /* code */
    break;  

  case AWS_WEBSERVER_RESPONCE:
    /* code */
    break;  

  default:
    break;
  }

  return status;
}

static void AwsDataMngrTaskHndlr(void *argument)
{
  aws_data_mngr_t aws_data = {0};

  for(;;)
  {
    if (RV_SUCCESS == aws_data_get_from_queue(&aws_data))
    {
      if (RV_SUCCESS == aws_data_mngr_check_msg_integrity(&aws_data))
      {
        aws_data_hndlr(&aws_data);
      }
    }
    osDelay(AWS_DATA_MNGR_TASK_DELAY_MS);
  }
}
