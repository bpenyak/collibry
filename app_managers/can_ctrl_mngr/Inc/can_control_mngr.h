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
#include "drs.h"
#include "logs.h"

#define CAN_CTRL_QUEUE_MSG_PRIOR      0
#define CAN_CTRL_QUEUE_MSG_TIMEOUT    50

#define CAN_CTRL_1_RX_QUEUE_MSG_TIMEOUT   0
#define CAN_CTRL_2_RX_QUEUE_MSG_TIMEOUT   0

#define CAN_CTRL_TX_TASK_STACK_SIZE  1024 * 4
#define CAN_CTRL_TX_TASK_PRIORITY    (osPriority_t) osPriorityLow
#define CAN_CTRL_TX_TASK_NAME        "canTxTask"
#define CAN_CTRL_TX_TASK_DELAY_MS    10

#define CAN_CTRL_RX_TASK_STACK_SIZE  1024 * 5
#define CAN_CTRL_RX_TASK_PRIORITY    (osPriority_t) osPriorityRealtime
#define CAN_CTRL_RX_TASK_NAME        "canRxTask"
#define CAN_CTRL_RX_TASK_DELAY_MS    1

#define CAN_CTRL_SLOT_LENGH          50
// #define CAN_CTRL_SLOT_LENGH          256
#define CAN_CTRL_MIN_DATA_BIT        0
#define CAN_CTRL_MAX_DATA_BIT        (CAN_MAX_DATA_LEN * 8)

#define CAN_CTRL_MIN_COLLECT_TIME_MS    1000
#define CAN_CTRL_MAX_COLLECT_TIME_MS    100000
#define CAN_CTRL_DEF_COLLECT_TIME_MS    0

#define CAN_CTRL_SLOT_SETTINGS_INIT  {            \
  .can_id = CAN_UNDEF,                            \
  .dr_id = 0,                                     \
  .msg_id = 0,                                    \
  .start_bit = CAN_CTRL_MIN_DATA_BIT,             \
  .stop_bit = CAN_CTRL_MIN_DATA_BIT,              \
  .collection_type = CAN_CTRL_COLLECT_BY_TIME,    \
  .frequency_ms = CAN_CTRL_DEF_COLLECT_TIME_MS,   \
  .is_init = CAN_CTRL_SLOT_NOT_INIT,              \
}

#define CAN_CTRL_HANDLE_DATA_INIT      {    \
  .can_id = CAN_UNDEF,                      \
  .msg_id = 0,                              \
  .start_bit = CAN_CTRL_MIN_DATA_BIT,       \
  .stop_bit = CAN_CTRL_MIN_DATA_BIT,        \
  .msg_data = {0},                          \
  .epoch_time = 0,                          \
  .datetime = {0},                          \
  .is_init = CAN_CTRL_SLOT_NOT_INIT,        \
}


typedef enum 
{
  CAN_CTRL_COLLECT_BY_TIME = 0,
  CAN_CTRL_COLLECT_BY_CHANGE,
  CAN_CTRL_COLLECT_TYPE_COUNT,
}can_ctrl_collection_type_t;

typedef enum 
{
  CAN_CTRL_SLOT_NOT_INIT = 0xABCD,
  CAN_CTRL_SLOT_INIT = 0xDCBA,
}can_slot_setting_init_t;

typedef struct 
{
  can_number_t   can_id;
  uint32_t  msg_id;
  uint8_t   start_bit;
  uint8_t   stop_bit;
  uint8_t   msg_data[CAN_MAX_DATA_LEN];
  uint64_t  epoch_time;
  rtc_datetime_t datetime;
  can_slot_setting_init_t is_init;
}can_data_hndl_t;

typedef struct 
{
  can_number_t   can_id;
  uint32_t  dr_id;
  uint32_t  msg_id;
  uint8_t   start_bit;
  uint8_t   stop_bit;
  can_ctrl_collection_type_t collection_type;
  uint32_t  frequency_ms;
  can_slot_setting_init_t is_init;
}can_slot_settings_t;


void canTxTaskHndlr(void *argument);
void canRxTaskHndlr(void *argument);

RV_t can_ctrl_init(void);
RV_t can_ctrl_deinit(void);

RV_t can_ctrl_set_settings_to_slot_for_number(uint16_t slot_number, can_slot_settings_t datasettings);
RV_t can_ctrl_set_settings_to_slot(can_slot_settings_t datasettings);
RV_t can_ctrl_delete_settings_from_slot(uint16_t slot_number);
RV_t can_ctrl_get_settings_from_slot(uint16_t slot_number, can_slot_settings_t *datasettings);
RV_t can_ctrl_delete_all_settings_from_slots(void);
RV_t can_controll_send_data_validator(can_data_t can_exec_data);

RV_t can_ctrl_init_filter(void);


#ifdef __cplusplus
}
#endif

#endif /* __CAN_CTRL_H__ */
