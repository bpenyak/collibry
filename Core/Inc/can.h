/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    can.h
  * @brief   This file contains all the function prototypes for
  *          the can.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CAN_H__
#define __CAN_H__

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
/* USER CODE END Includes */

extern CAN_HandleTypeDef hcan1;

extern CAN_HandleTypeDef hcan2;

/* USER CODE BEGIN Private defines */
#define CAN_1_TX_TEST_ID	  0x620
#define CAN_2_TX_TEST_ID	  0x333

#define CAN_1_ID_START	  0x620
#define CAN_1_ID_END	    0x681

#define CAN_2_ID_START	  0x228
#define CAN_2_ID_END	    0x428

#define CAN_MAX_DATA_LEN        8

#define CAN_TX_QUEUE_LENGHT        32
#define CAN_1_RX_QUEUE_LENGHT      32
#define CAN_2_RX_QUEUE_LENGHT      32
#define CAN_QUEUE_MSG_PRIOR     0
#define CAN_TX_QUEUE_MSG_TIMEOUT   100
#define CAN_1_RX_QUEUE_MSG_TIMEOUT   0
#define CAN_2_RX_QUEUE_MSG_TIMEOUT   0

#define CAN_MAILBOX_NUM       0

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
  .canNum = CAN_UNDEF,                      \
  .msgId = 0,                               \
  .startBit = CAN_MIN_DATA_BIT,             \
  .stopBit = CAN_MIN_DATA_BIT,              \
  .collectionType = CAN_COLLECT_BUY_TIME,   \
  .frequencyInMs = CAN_MIN_COLLECT_TIME_MS, \
}

#define CAN_SLOT_DATA_INIT      {     \
  .canNum = CAN_UNDEF,                \
  .msgId = 0,                         \
  .startBit = CAN_MIN_DATA_BIT,       \
  .stopBit = CAN_MIN_DATA_BIT,        \
  .msgData = {0},                     \
  .epochTime = 0,                     \
  .datetime = {0},                    \
}

typedef enum 
{
  CAN_UNDEF = 0,
  CAN_1,
  CAN_2,
  CAN_MAX_VAL,
}can_number_t;

typedef struct 
{
  can_number_t   canNum;
  uint32_t  msgId;
  uint8_t   msgLen;
  uint8_t   msgData[CAN_MAX_DATA_LEN];
  rtc_datetime_t datetime;
  uint32_t  epochTime;
}can_data_t;

typedef enum 
{
  CAN_COLLECT_BUY_TIME = 0,
  CAN_COLLECT_BUY_CHANGE,
}can_collection_type_t;

typedef struct 
{
  can_number_t   canNum;
  uint32_t  msgId;
  uint8_t   startBit;
  uint8_t   stopBit;
  uint8_t   msgData[CAN_MAX_DATA_LEN];
  uint32_t  epochTime;
  rtc_datetime_t datetime;
}can_slot_data_t;

typedef struct 
{
  can_number_t   canNum;
  uint32_t  msgId;
  uint8_t   startBit;
  uint8_t   stopBit;
  can_collection_type_t collectionType;
  uint16_t  frequencyInMs;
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

/* USER CODE END Private defines */

void MX_CAN1_Init(void);
void MX_CAN2_Init(void);

/* USER CODE BEGIN Prototypes */

osMessageQueueId_t get_canTxQueueHandler(void);
osMessageQueueId_t get_can1RxQueueHandler(void);
osMessageQueueId_t get_can2RxQueueHandler(void);

void canTxTaskHndlr(void *argument);
void canRxTaskHndlr(void *argument);

RV_t can_data_xmtr_send(can_data_t tx_data);
RV_t can_data_xmtr_init(void);
RV_t can_data_xmtr_deinit(void);

RV_t can_ctrl_init(void);
RV_t can_ctrl_deinit(void);

RV_t can_ctrl_set_settings_to_slot(can_slot_settings_t datasettings);
RV_t can_ctrl_delete_settings_from_slot(uint32_t msg_id);
RV_t can_ctrl_delete_all_settings_from_slots(void);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __CAN_H__ */

