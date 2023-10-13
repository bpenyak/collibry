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
#include "logs.h"
#include "device_cfg.h"
#include "qspi_mngr.h"
/* USER CODE END Includes */

extern CAN_HandleTypeDef hcan1;

extern CAN_HandleTypeDef hcan2;

/* USER CODE BEGIN Private defines */

#define CAN_LOGS_ENABLE     1

#define CAN_1_TX_TEST_ID	  0x620
#define CAN_2_TX_TEST_ID	  0x333

#define OTWC_REQUEST_ID  0x7E0
#define OTWC_RESPONCE_ID 0x7E8
#define OTWC_CAN_ID      CAN_1

#define CAN_1_ID_START	  0x0
#define CAN_1_ID_END	    0xFFF
// #define CAN_1_ID_START	  0x620
// #define CAN_1_ID_END	    0x681

#define CAN_2_ID_START	  0x0
#define CAN_2_ID_END	    0xFFF
// #define CAN_2_ID_START	  0x228
// #define CAN_2_ID_END	    0x428

#define CAN_MAX_DATA_LEN        8

#define CAN_TX_QUEUE_LENGHT        32
#define CAN_1_RX_QUEUE_LENGHT      300
#define CAN_2_RX_QUEUE_LENGHT      300
#define CAN_SPEED_QUEUE_LENGHT      2
#define CAN_SPEED_QUEUE_MSG_TIMEOUT 0
#define CAN_QUEUE_MSG_PRIOR         0
#define CAN_TX_QUEUE_MSG_TIMEOUT  0

#define CAN_MAILBOX_NUM       0

#define CAN1_SPEED_DEF        500
#define CAN2_SPEED_DEF        125

typedef enum 
{
  CAN_UNDEF = 0,
  CAN_1,
  CAN_2,
  CAN_MAX_VAL,
}can_number_t;

typedef struct 
{
  can_number_t   can_id;
  uint32_t  msg_id;
  uint8_t   msg_len;
  uint8_t   msg_data[CAN_MAX_DATA_LEN];
  rtc_datetime_t datetime;
  uint64_t  epoch_time;
}can_data_t;

typedef struct 
{
  uint32_t  speed;
  uint32_t  prescaler;
  uint32_t  time_seg_1;
  uint32_t  time_seg_2;

}can_speed_settings_t;

typedef enum 
{
  CAN_SPEED_50 = 0,
  CAN_SPEED_80,
  CAN_SPEED_100,
  CAN_SPEED_125,
  CAN_SPEED_150,
  CAN_SPEED_175,
  CAN_SPEED_200,
  CAN_SPEED_225,
  CAN_SPEED_250,
  CAN_SPEED_275,
  CAN_SPEED_300,
  CAN_SPEED_500,
  CAN_SPEED_1000,

  CAN_SPEED_MAX_VAL,
}can_speed_t;

typedef struct 
{
  can_number_t    can_id;
  uint16_t        can_speed;
}can_settings_t;

#define CAN_SPEED_SETTINGS_INIT(spd, presc, seg_1, seg_2)  {            \
  .speed = spd,                     \
  .prescaler = presc,               \
  .time_seg_1 = seg_1,              \
  .time_seg_2 = seg_2,              \
}

/* USER CODE END Private defines */

void MX_CAN1_Init(void);
void MX_CAN2_Init(void);

/* USER CODE BEGIN Prototypes */

osMessageQueueId_t get_canTxQueueHandler(void);
osMessageQueueId_t get_can1RxQueueHandler(void);
osMessageQueueId_t get_can2RxQueueHandler(void);
osMessageQueueId_t get_canSpeedQueueHandler(void);

RV_t get_msg_from_queue(osMessageQueueId_t mq_id, void *msg_ptr, uint8_t *msg_prio, uint32_t timeout);
RV_t set_msg_to_queue(osMessageQueueId_t mq_id, const void *msg_ptr, uint8_t msg_prio, uint32_t timeout);

RV_t can_data_xmtr_send(can_data_t tx_data);
RV_t can_data_xmtr_init(void);
RV_t can_data_xmtr_deinit(void);
RV_t can_transmite_message(CAN_HandleTypeDef *hcan, const CAN_TxHeaderTypeDef *pHeader,const uint8_t aData[], uint32_t *pTxMailbox);
uint32_t get_tx_mailboxes_level(const CAN_HandleTypeDef *hcan);
RV_t can_check_speed_setting(uint16_t can_speed);

RV_t can_set_speed(can_settings_t can_setting);
RV_t can_get_speed(can_settings_t *can_setting);
RV_t init_can_speed(void);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __CAN_H__ */

