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
#define CAN_QUEUE_MSG_PRIOR        0
#define CAN_TX_QUEUE_MSG_TIMEOUT   100

#define CAN_MAILBOX_NUM       0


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
  uint32_t  epoch_time;
}can_data_t;


/* USER CODE END Private defines */

void MX_CAN1_Init(void);
void MX_CAN2_Init(void);

/* USER CODE BEGIN Prototypes */

osMessageQueueId_t get_canTxQueueHandler(void);
osMessageQueueId_t get_can1RxQueueHandler(void);
osMessageQueueId_t get_can2RxQueueHandler(void);

RV_t get_msg_from_queue(osMessageQueueId_t mq_id, void *msg_ptr, uint8_t *msg_prio, uint32_t timeout);
RV_t set_msg_to_queue(osMessageQueueId_t mq_id, const void *msg_ptr, uint8_t msg_prio, uint32_t timeout);

RV_t can_data_xmtr_send(can_data_t tx_data);
RV_t can_data_xmtr_init(void);
RV_t can_data_xmtr_deinit(void);
RV_t can_transmite_message(CAN_HandleTypeDef *hcan, const CAN_TxHeaderTypeDef *pHeader,const uint8_t aData[], uint32_t *pTxMailbox);
uint32_t get_tx_mailboxes_level(const CAN_HandleTypeDef *hcan);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __CAN_H__ */

