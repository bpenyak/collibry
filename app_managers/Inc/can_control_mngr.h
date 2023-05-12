/**
  ******************************************************************************
  * @file    can_control_mngr.h
  * @brief   This file contains all the function prototypes for
  *          the can_control_mngr.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CAN_CTRL_H__
#define __CAN_CTRL_H__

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
#include "can_control_mngr.h"


#define CAN_TX_TASK_STACK_SIZE  1024 * 4
#define CAN_TX_TASK_PRIORITY    (osPriority_t) osPriorityLow
#define CAN_TX_TASK_NAME        "canTxTask"
#define CAN_TX_TASK_DELAY_MS    10

#define CAN_RX_TASK_STACK_SIZE  1024 * 4
#define CAN_RX_TASK_PRIORITY    (osPriority_t) osPriorityNormal
#define CAN_RX_TASK_NAME        "canRxTask"
#define CAN_RX_TASK_DELAY_MS    1

#define CAN_SLOT_LENGH          50
#define CAN_MIN_DATA_BIT        0
#define CAN_MAX_DATA_BIT        (CAN_MAX_DATA_LEN * 8)

#define CAN_MIN_COLLECT_TIME_MS    1000
#define CAN_MAX_COLLECT_TIME_MS    100000

#define CAN_SLOT_SETTINGS_INIT  {           \
  .can_id = CAN_UNDEF,                      \
  .msg_id = 0,                              \
  .start_bit = CAN_MIN_DATA_BIT,            \
  .stop_bit = CAN_MIN_DATA_BIT,             \
  .collection_type = CAN_COLLECT_BY_TIME,  \
  .frequency_ms = CAN_MIN_COLLECT_TIME_MS,  \
}

#define CAN_SLOT_DATA_INIT      {     \
  .can_id = CAN_UNDEF,                \
  .msg_id = 0,                        \
  .start_bit = CAN_MIN_DATA_BIT,      \
  .stop_bit = CAN_MIN_DATA_BIT,       \
  .msg_data = {0},                    \
  .epoch_time = 0,                    \
  .datetime = {0},                    \
}


typedef enum 
{
  CAN_COLLECT_BY_TIME = 0,
  CAN_COLLECT_BY_CHANGE,
}can_collection_type_t;

typedef struct 
{
  can_number_t   can_id;
  uint32_t  msg_id;
  uint8_t   start_bit;
  uint8_t   stop_bit;
  uint8_t   msg_data[CAN_MAX_DATA_LEN];
  uint32_t  epoch_time;
  rtc_datetime_t datetime;
}can_slot_data_t;

typedef struct 
{
  can_number_t   can_id;
  uint32_t  msg_id;
  uint8_t   start_bit;
  uint8_t   stop_bit;
  can_collection_type_t collection_type;
  uint16_t  frequency_ms;
}can_slot_settings_t;

typedef enum 
{
  CAN_ADD_TX_MESSAGE_ERR = 0,
  CAN_MAILBOX_FREE_LEVEL_ERR,
  CAN_INIT_ERR,
  CAN_DEINIT_ERR,
  CAN_DATA_SEND_ERR,
  CAN_SET_DATA_TO_SLOT_ERR,
  CAN_GET_DATA_FROM_SLOT_ERR,
  CAN_SET_SETTINGS_TO_SLOT_ERR,
  CAN_INIT_QUEUE_ERR,
  CAN_SETTINGS_INIT_ERR,
  CAN_NUMBER_ERR,
  CAN_DATA_COLLECT_TYPE_ERR,
  CAN_DELETE_RECORD_ERR,
  CAN_DELETE_SETTING_ERR,
}can_error_type_t;


void canTxTaskHndlr(void *argument);
void canRxTaskHndlr(void *argument);

RV_t can_ctrl_init(void);
RV_t can_ctrl_deinit(void);

RV_t can_ctrl_set_settings_to_slot(can_slot_settings_t datasettings);
RV_t can_ctrl_delete_settings_from_slot(uint32_t msg_id);
RV_t can_ctrl_delete_all_settings_from_slots(void);


#ifdef __cplusplus
}
#endif

#endif /* __CAN_CTRL_H__ */
