/**
  ******************************************************************************
  * @file    aws_data_mngr.h
  * @brief   This file contains all the function prototypes for
  *          the aws_data_mngr.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __AWS_DATA_MNGR__
#define __AWS_DATA_MNGR__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */
#include "common_types.h"
#include "cmsis_os.h"
#include "queue.h"
#include "rtc.h"
#include <stdbool.h>
#include "can.h"
#include "drs.h"
#include "logs.h"
#include "can_comm_otwc.h"

#define AWS_DATA_MNGR_TASK_NAME         "aws_data_mngr_tsk"
#define AWS_DATA_MNGR_TASK_STACK_SIZE   1024 * 22
#define AWS_DATA_MNGR_TASK_PRIORITY     osPriorityNormal
#define AWS_DATA_MNGR_TASK_DELAY_MS     5
#define AWS_DATA_MNGR_QUEUE_LENGHT      8
#define AWS_DATA_MAX_SIZE               1024 * 2
#define AWS_DATA_TOPIC_NAME_MAX_SIZE    200
#define AWS_DATA_QUEUE_MSG_PRIOR        0
#define AWS_DATA_TX_QUEUE_MSG_TIMEOUT   100
#define AWS_DATA_COMMAND_MAX_SIZE       100

#define AWS_DATA_MAX_FIND_SEPARATOR_SIZE  20

#define AWS_DATA_COMMAND_STORAGE_MAX_SIZE 256
#define AWS_DATA_SUBCOMMAND_SIZE        100
#define AWS_DATA_COMMAND_GET            "GET"
#define AWS_DATA_COMMAND_SET            "SET"
#define AWS_DATA_RESP_BUFF_LEN          AWS_DATA_MAX_SIZE

#define AWS_DATA_MSG_ARG_DELIMITER      ','
#define AWS_DATA_MSG_STR_TERMINATOR     ';'
#define AWS_DATA_MSG_STR_END            ";\n"
#define AWS_DATA_MSG_ARG_SEPARATOR      '='
#define AWS_DATA_MSG_ARG_END            '\0'


#define AWS_DATA_MSG_TYPE_STR           "MSG.TYPE="
#define AWS_DATA_MSG_START_STR          "MSG.START;"
#define AWS_DATA_MSG_END_STR            "MSG.END;"

#define AWS_DATA_COMMAND_GET_START_STR  "MSG.START;\nMSG.TYPE=2;\nDID=%X;\n"
#define AWS_DATA_COMMAND_GET_END_STR    "MSG.END;\n"

#define SET_COMMAND_STORAGE_TO_DEF  {              \
  .command_type = AWS_COMMANG_MAX_TYPE_SIZE,       \
  .command_module = AWS_CONFIG_MAX_SIZE,           \
  .command_data = {0},                             \
  .command_in_str = {0},                           \
  .data_set_cb = NULL,                             \
  .data_get_cb = NULL,                             \
  .is_init = false,                                \
}                                                  

#define SET_COMMAND_STRING_TO_DEF  {       \
  .command_data = {0},                     \
  .is_init = false,                        \
}  

#define SET_SUBCOMMAND_STRING_TO_DEF  {    \
  .command_module = AWS_CONFIG_MAX_SIZE,   \
  .subcommand_in_str = {0},                \
}  

typedef enum
{
  AWS_DATA_MSG_DIR_INCOMING = 0,
  AWS_DATA_MSG_DIR_OUTCOMING,

  AWS_DATA_MSG_DIR_COUNT
} aws_data_msg_dir_t;

typedef struct 
{
  char               topic_name[AWS_DATA_TOPIC_NAME_MAX_SIZE];
  uint16_t           topic_name_length;
  uint8_t            payload[AWS_DATA_MAX_SIZE];
  size_t             payload_length;
  aws_data_msg_dir_t dir;
}aws_data_msg_t;

typedef enum
{
  AWS_TELEMETRY_DATA = 0,
  AWS_COMMAND_TO_DEVICE,
  AWS_COMMAND_RESPONSE,
  AWS_COMMAND_EXECUTION,
  AWS_DEVICE_SYS_STATUS,
  AWS_WEBSERVER_RESPONSE,
  AWS_DATA_MSG_TYPE_MAX_SIZE,
}aws_data_msg_type_t;

typedef enum
{
  AWS_COMMAND_TYPE_SET = 0,
  AWS_COMMAND_TYPE_GET,
  AWS_COMMANG_MAX_TYPE_SIZE,
}aws_data_config_command_type_t;

typedef enum
{
  AWS_CONFIG_DATA_RECORD = 0,
  AWS_CONFIG_DEVICE_ID,
  AWS_CONFIG_CAN_BITRATE,
  AWS_CONFIG_GET_CAN_BITRATE,
  AWS_CONFIG_GPS_FREQ,
  AWS_CONFIG_GPI,
  AWS_CONFIG_GPO,
  AWS_CONFIG_ADC,
  AWS_CONFIG_TELEMETRY,
  AWS_CONFIG_RAPID_MODE,
  AWS_SET_SMS_MSG,
  AWS_SET_CAN_MSG,
  AWS_SET_DBG_LOG,
  AWS_SEND_OTWC_MSG,
  AWS_ENABLE_RAPID_MODE,
  AWS_CONFIG_OTWC_DATA,
  AWS_EXEC_REBOOT,
  AWS_CONFIG_MAX_SIZE,
}aws_config_command_module_t;

#pragma pack(push, 4)

typedef struct 
{
  aws_config_command_module_t command_module;
  uint8_t subcommand_in_str[AWS_DATA_SUBCOMMAND_SIZE];
}aws_config_subcommand_data_t;

typedef struct 
{
  uint8_t sms_number_str[AWS_DATA_SUBCOMMAND_SIZE];
  uint8_t sms_msg_str[AWS_DATA_COMMAND_MAX_SIZE];
}aws_sms_msg_data_t;

typedef struct aws_config_command
{
  aws_data_config_command_type_t  command_type;
  aws_config_command_module_t     command_module;
    union
    { 
        aws_sms_msg_data_t      sms_data;
        can_settings_t          can_setting;
        can_slot_settings_t     can_slot_setting;
        drs_rapid_mode_t        rm_data;
        uint8_t                 rm_state;
        gpio_data_t             gpio;
        drs_telemetry_conf_t    telemetry_conf;
        can_data_t              can_exec_data;
        otwc_record_cfg_descr_t otwc_data;
        uint8_t                 device_id[10];
        uint32_t                gps_freq;
        uint8_t                 dbg_log_status;
        //All default values must be zero
    } command_data;
  uint8_t command_in_str[AWS_DATA_SUBCOMMAND_SIZE];
  RV_t (*data_set_cb)(struct aws_config_command *cmd_storage, uint8_t *response);
  RV_t (*data_get_cb)(struct aws_config_command *cmd_storage, uint8_t *response);
  bool  is_init;
}aws_config_command_t;

typedef struct 
{
  uint8_t command_data[AWS_DATA_COMMAND_MAX_SIZE];
  bool    is_init;
}aws_config_command_string_t;

#pragma pack(pop)

RV_t aws_data_mngr_init(void);
RV_t aws_data_mngr_deinit(void);


RV_t aws_data_set_to_queue(aws_data_msg_t aws_data);
RV_t aws_data_mngr_check_topic_name(const uint8_t *data);
RV_t aws_data_mngr_check_msg_integrity(aws_data_msg_t *msg);
uint8_t* aws_get_subcommand_str(aws_config_command_module_t command_module);
uint16_t get_start_index_substr_in_str(uint8_t *str, uint8_t *substr);

void aws_data_mngr_dbg_lod_stat_set(uint8_t status);
uint8_t aws_data_mngr_dbg_lod_stat_get(void);
RV_t aws_response_data_to_otwc_topic(uint8_t *response_data);



#ifdef __cplusplus
}
#endif

#endif /* __AWS_DATA_MNGR__ */
