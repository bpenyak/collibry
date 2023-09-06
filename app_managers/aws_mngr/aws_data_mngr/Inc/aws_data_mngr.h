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


//#define AWS_DATA_MNGR_LOG_ENABLE 1
#define AWS_DATA_MNGR_TASK_NAME         "aws_data_mngr_tsk"
#define AWS_DATA_MNGR_TASK_STACK_SIZE   1024 * 10
#define AWS_DATA_MNGR_TASK_PRIORITY     osPriorityNormal
#define AWS_DATA_MNGR_TASK_DELAY_MS     5
#define AWS_DATA_MNGR_QUEUE_LENGHT      5
#define AWS_DATA_MAX_SIZE               1024 * 2
#define AWS_DATA_TOPIC_NAME_MAX_SIZE    200
#define AWS_DATA_QUEUE_MSG_PRIOR        0
#define AWS_DATA_TX_QUEUE_MSG_TIMEOUT   100

#define AWS_DATA_MSG_STR_TERMINATOR     ';'

#define AWS_DATA_MSG_TYPE_STR           "MSG.TYPE="
#define AWS_DATA_MSG_START_STR          "MSG.START;"
#define AWS_DATA_MSG_END_STR            "MSG.END;"

typedef struct 
{
  char      topic_name[AWS_DATA_TOPIC_NAME_MAX_SIZE];
  uint16_t  topic_name_length;
  uint8_t   payload[AWS_DATA_MAX_SIZE];
  size_t    payload_length;
}aws_data_mngr_t;

typedef enum
{
  AWS_TELEMETRY_DATA = 0,
  AWS_COMMAND_TO_DEVICE,
  AWS_COMMAND_RESPONCE,
  AWS_DEVICE_SYS_STATUS,
  AWS_WEBSERVER_RESPONCE,
  AWS_DATA_MSG_TYPE_MAX_SIZE,
}aws_data_msg_type_t;

RV_t aws_data_mngr_init(void);
RV_t aws_data_mngr_deinit(void);

RV_t aws_data_set_to_queue(aws_data_mngr_t aws_data);
RV_t aws_data_mngr_check_topic_name(uint8_t *data);
RV_t aws_data_mngr_check_msg_integrity(aws_data_mngr_t *msg);


#ifdef __cplusplus
}
#endif

#endif /* __AWS_DATA_MNGR__ */
