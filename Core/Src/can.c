/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    can.c
  * @brief   This file provides code for the configuration
  *          of the CAN instances.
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
/* Includes ------------------------------------------------------------------*/
#include "can.h"

/* USER CODE BEGIN 0 */

#include "string.h"
#include "flash_common.h"
#include "mem_helper.h"
/* define functions prototypes*/

extern osMessageQueueId_t qspiQueueHandle;

static RV_t can_queue_init(void);
static void can_queue_deinit(void);
static RV_t flash_get_can_speed(can_number_t can_id, can_settings_t *can_setting);
static void can_1_init_with_speed(can_speed_settings_t speed_setting);
static void can_2_init_with_speed(can_speed_settings_t speed_setting);

static can_speed_settings_t can_speed_settings[CAN_SPEED_MAX_VAL] = {
        CAN_SPEED_SETTINGS_INIT(50, 120, CAN_BS1_4TQ, CAN_BS2_4TQ), //50kb
        CAN_SPEED_SETTINGS_INIT(80, 75, CAN_BS1_4TQ, CAN_BS2_4TQ),  //80kb
        CAN_SPEED_SETTINGS_INIT(100, 60, CAN_BS1_4TQ, CAN_BS2_4TQ),  //100kb
        CAN_SPEED_SETTINGS_INIT(125, 48, CAN_BS1_4TQ, CAN_BS2_4TQ),  //125kb
        CAN_SPEED_SETTINGS_INIT(150, 40, CAN_BS1_4TQ, CAN_BS2_4TQ),  //150kb
        CAN_SPEED_SETTINGS_INIT(175, 103, CAN_BS1_1TQ, CAN_BS2_1TQ), //175kb 	//  174757kbps - need to testing
        CAN_SPEED_SETTINGS_INIT(200, 30, CAN_BS1_4TQ, CAN_BS2_4TQ),  //200kb
        CAN_SPEED_SETTINGS_INIT(225, 30, CAN_BS1_3TQ, CAN_BS2_4TQ),  //225kb
        CAN_SPEED_SETTINGS_INIT(250, 24, CAN_BS1_4TQ, CAN_BS2_4TQ),  //250kb
        CAN_SPEED_SETTINGS_INIT(275, 49, CAN_BS1_1TQ, CAN_BS2_2TQ),  //275kb   //  275510kbps - need to testing
        CAN_SPEED_SETTINGS_INIT(300, 20, CAN_BS1_4TQ, CAN_BS2_4TQ),  //300kb
        CAN_SPEED_SETTINGS_INIT(500, 12, CAN_BS1_4TQ, CAN_BS2_4TQ),  //500kb
        CAN_SPEED_SETTINGS_INIT(1000, 6, CAN_BS1_4TQ, CAN_BS2_4TQ),   //1000kb
};

static can_settings_t can_1_setting = {0};
static can_settings_t can_2_setting = {0};

/* end define functions prototypes*/

/* Definitions for CAN TX  queue*/
static osMessageQueueId_t canSpeedQueueHandle;

const osMessageQueueAttr_t canSpeedQueue_attributes = {
  .name = "canSpeedQueue"
};

osMessageQueueId_t get_canSpeedQueueHandler(void)
{
  return canSpeedQueueHandle;
}

/* Definitions for CAN TX  queue*/
static osMessageQueueId_t canTxQueueHandle;

const osMessageQueueAttr_t canTxQueue_attributes = {
  .name = "canTxQueue"
};

osMessageQueueId_t get_canTxQueueHandler(void)
{
  return canTxQueueHandle;
}

/* Definitions for CAN1 RX queue*/
const osMessageQueueAttr_t can1RxQueue_attributes = {
  .name = "can1RxQueue"
};

static osMessageQueueId_t can1RxQueueHandle;

osMessageQueueId_t get_can1RxQueueHandler(void)
{
  return can1RxQueueHandle;
}

/* Definitions for CAN2 RX queue*/
const osMessageQueueAttr_t can2RxQueue_attributes = {
  .name = "can2RxQueue"
};

static osMessageQueueId_t can2RxQueueHandle;

osMessageQueueId_t get_can2RxQueueHandler(void)
{
  return can2RxQueueHandle;
}

/* CAN 1, CAN 2 RX callback functions */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  can_data_t            can_rx_data = {0};
  CAN_RxHeaderTypeDef   RxHeader;
  uint8_t               RxData[CAN_MAX_DATA_LEN] = {0};
  BaseType_t            xHigherPriorityTaskWoken = pdFALSE;
  rtc_datetime_t        datetime = {0};

  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) == HAL_OK)
  {
      can_rx_data.can_id = CAN_1;
      can_rx_data.msg_id = RxHeader.StdId;
      can_rx_data.msg_len = RxHeader.DLC;

      sdrammemcpy(can_rx_data.msg_data, RxData, can_rx_data.msg_len);
      get_datetime(&datetime);
      sdrammemcpy(&can_rx_data.datetime, &datetime, sizeof(rtc_datetime_t));

      can_rx_data.epoch_time = RTC_ToEpoch(&datetime.time, &datetime.date);
      xQueueSendToFrontFromISR(get_can1RxQueueHandler(), &can_rx_data, &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
  }
}

void HAL_CAN_RxFifo1MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
	  can_data_t            can_rx_data = {0};
	  CAN_RxHeaderTypeDef   RxHeader;
	  uint8_t               RxData[CAN_MAX_DATA_LEN] = {0};
    BaseType_t            xHigherPriorityTaskWoken = pdFALSE;
    rtc_datetime_t        datetime = {0};

  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO1, &RxHeader, RxData) == HAL_OK)
  {
      can_rx_data.can_id = CAN_2;
      can_rx_data.msg_id = RxHeader.StdId;
      can_rx_data.msg_len = RxHeader.DLC;

      sdrammemcpy(can_rx_data.msg_data, RxData, can_rx_data.msg_len);
      get_datetime(&datetime);
      sdrammemcpy(&can_rx_data.datetime, &datetime, sizeof(rtc_datetime_t));

      can_rx_data.epoch_time = RTC_ToEpoch(&datetime.time, &datetime.date);

      xQueueSendToFrontFromISR(get_can2RxQueueHandler(), &can_rx_data, &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
  }
}

/* USER CODE END 0 */

CAN_HandleTypeDef hcan1;
CAN_HandleTypeDef hcan2;

/* CAN1 init function */
void MX_CAN1_Init(void)
{

  /* USER CODE BEGIN CAN1_Init 0 */

  /* USER CODE END CAN1_Init 0 */

  /* USER CODE BEGIN CAN1_Init 1 */

  /* USER CODE END CAN1_Init 1 */
  hcan1.Instance = CAN1;
  hcan1.Init.Prescaler = 12;
  hcan1.Init.Mode = CAN_MODE_NORMAL;
  hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan1.Init.TimeSeg1 = CAN_BS1_4TQ;
  hcan1.Init.TimeSeg2 = CAN_BS2_4TQ;
  hcan1.Init.TimeTriggeredMode = DISABLE;
  hcan1.Init.AutoBusOff = DISABLE;
  hcan1.Init.AutoWakeUp = DISABLE;
  hcan1.Init.AutoRetransmission = DISABLE;
  hcan1.Init.ReceiveFifoLocked = DISABLE;
  hcan1.Init.TransmitFifoPriority = DISABLE;
  if (HAL_CAN_Init(&hcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN1_Init 2 */

  CAN_FilterTypeDef hcan1_filter;

  hcan1_filter.FilterMaskIdHigh = 0x0000;
  hcan1_filter.FilterMaskIdLow = 0x0000;
  hcan1_filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  hcan1_filter.FilterBank = 0;
  hcan1_filter.FilterMode = CAN_FILTERMODE_IDMASK;
  hcan1_filter.FilterScale = CAN_FILTERSCALE_32BIT;
  hcan1_filter.FilterActivation = CAN_FILTER_ENABLE;
  hcan1_filter.SlaveStartFilterBank = 14;

  if (HAL_CAN_ConfigFilter(&hcan1, &hcan1_filter) != HAL_OK) {
    Error_Handler();
  }

	/* Start the CAN peripheral */
	if (HAL_CAN_Start(&hcan1) != HAL_OK)
	{
	  Error_Handler();
	}
  
  /* Activated CAN RX notification */
	if (HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
	{
		Error_Handler();
	}
  /* USER CODE END CAN1_Init 2 */

}
/* CAN2 init function */
void MX_CAN2_Init(void)
{

  /* USER CODE BEGIN CAN2_Init 0 */

  /* USER CODE END CAN2_Init 0 */

  /* USER CODE BEGIN CAN2_Init 1 */

  /* USER CODE END CAN2_Init 1 */
  hcan2.Instance = CAN2;
  hcan2.Init.Prescaler = 48;
  hcan2.Init.Mode = CAN_MODE_NORMAL;
  hcan2.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan2.Init.TimeSeg1 = CAN_BS1_4TQ;
  hcan2.Init.TimeSeg2 = CAN_BS2_4TQ;
  hcan2.Init.TimeTriggeredMode = DISABLE;
  hcan2.Init.AutoBusOff = DISABLE;
  hcan2.Init.AutoWakeUp = DISABLE;
  hcan2.Init.AutoRetransmission = DISABLE;
  hcan2.Init.ReceiveFifoLocked = DISABLE;
  hcan2.Init.TransmitFifoPriority = DISABLE;
  if (HAL_CAN_Init(&hcan2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN2_Init 2 */
  CAN_FilterTypeDef hcan2_filter;

  hcan2_filter.FilterMaskIdHigh = 0x0000;
  hcan2_filter.FilterMaskIdLow = 0x0000;
  hcan2_filter.FilterFIFOAssignment = CAN_FILTER_FIFO1;
  hcan2_filter.FilterBank = 14;
  hcan2_filter.FilterMode = CAN_FILTERMODE_IDMASK;
  hcan2_filter.FilterScale = CAN_FILTERSCALE_32BIT;
  hcan2_filter.FilterActivation = CAN_FILTER_ENABLE;
  //hcan2_filter.SlaveStartFilterBank = 14;
  
  if (HAL_CAN_ConfigFilter(&hcan2, &hcan2_filter) != HAL_OK) {
    Error_Handler();
  }

	/* Start the CAN peripheral */
	if (HAL_CAN_Start(&hcan2) != HAL_OK)
	{
	  Error_Handler();
	}
  
  /* Activated CAN RX notification */
	if (HAL_CAN_ActivateNotification(&hcan2, CAN_IT_RX_FIFO1_MSG_PENDING) != HAL_OK)
	{
		Error_Handler();
	}
  /* USER CODE END CAN2_Init 2 */

}

static uint32_t HAL_RCC_CAN1_CLK_ENABLED=0;

void HAL_CAN_MspInit(CAN_HandleTypeDef* canHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(canHandle->Instance==CAN1)
  {
  /* USER CODE BEGIN CAN1_MspInit 0 */

  /* USER CODE END CAN1_MspInit 0 */
    /* CAN1 clock enable */
    HAL_RCC_CAN1_CLK_ENABLED++;
    if(HAL_RCC_CAN1_CLK_ENABLED==1){
      __HAL_RCC_CAN1_CLK_ENABLE();
    }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**CAN1 GPIO Configuration
    PA12     ------> CAN1_TX
    PA11     ------> CAN1_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_12|GPIO_PIN_11;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF9_CAN1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* CAN1 interrupt Init */
    HAL_NVIC_SetPriority(CAN1_RX0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(CAN1_RX0_IRQn);
  /* USER CODE BEGIN CAN1_MspInit 1 */

  /* USER CODE END CAN1_MspInit 1 */
  }
  else if(canHandle->Instance==CAN2)
  {
  /* USER CODE BEGIN CAN2_MspInit 0 */

  /* USER CODE END CAN2_MspInit 0 */
    /* CAN2 clock enable */
    __HAL_RCC_CAN2_CLK_ENABLE();
    HAL_RCC_CAN1_CLK_ENABLED++;
    if(HAL_RCC_CAN1_CLK_ENABLED==1){
      __HAL_RCC_CAN1_CLK_ENABLE();
    }

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**CAN2 GPIO Configuration
    PB5     ------> CAN2_RX
    PB13     ------> CAN2_TX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_5|GPIO_PIN_13;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF9_CAN2;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* CAN2 interrupt Init */
    HAL_NVIC_SetPriority(CAN2_RX1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(CAN2_RX1_IRQn);
  /* USER CODE BEGIN CAN2_MspInit 1 */

  /* USER CODE END CAN2_MspInit 1 */
  }
}

void HAL_CAN_MspDeInit(CAN_HandleTypeDef* canHandle)
{

  if(canHandle->Instance==CAN1)
  {
  /* USER CODE BEGIN CAN1_MspDeInit 0 */

  /* USER CODE END CAN1_MspDeInit 0 */
    /* Peripheral clock disable */
    HAL_RCC_CAN1_CLK_ENABLED--;
    if(HAL_RCC_CAN1_CLK_ENABLED==0){
      __HAL_RCC_CAN1_CLK_DISABLE();
    }

    /**CAN1 GPIO Configuration
    PA12     ------> CAN1_TX
    PA11     ------> CAN1_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_12|GPIO_PIN_11);

    /* CAN1 interrupt Deinit */
    HAL_NVIC_DisableIRQ(CAN1_RX0_IRQn);
  /* USER CODE BEGIN CAN1_MspDeInit 1 */

  /* USER CODE END CAN1_MspDeInit 1 */
  }
  else if(canHandle->Instance==CAN2)
  {
  /* USER CODE BEGIN CAN2_MspDeInit 0 */

  /* USER CODE END CAN2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_CAN2_CLK_DISABLE();
    HAL_RCC_CAN1_CLK_ENABLED--;
    if(HAL_RCC_CAN1_CLK_ENABLED==0){
      __HAL_RCC_CAN1_CLK_DISABLE();
    }

    /**CAN2 GPIO Configuration
    PB5     ------> CAN2_RX
    PB13     ------> CAN2_TX
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_5|GPIO_PIN_13);

    /* CAN2 interrupt Deinit */
    HAL_NVIC_DisableIRQ(CAN2_RX1_IRQn);
  /* USER CODE BEGIN CAN2_MspDeInit 1 */

  /* USER CODE END CAN2_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

static RV_t can_queue_init(void)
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
    canTxQueueHandle = osMessageQueueNew (CAN_TX_QUEUE_LENGHT, sizeof(can_data_t), &canTxQueue_attributes);
    can1RxQueueHandle = osMessageQueueNew (CAN_1_RX_QUEUE_LENGHT, sizeof(can_data_t), &can1RxQueue_attributes);
    can2RxQueueHandle = osMessageQueueNew (CAN_2_RX_QUEUE_LENGHT, sizeof(can_data_t), &can2RxQueue_attributes);
    canSpeedQueueHandle = osMessageQueueNew (CAN_SPEED_QUEUE_LENGHT, sizeof(can_settings_t), &can2RxQueue_attributes);
  
    if ((NULL == canTxQueueHandle) 
          || (NULL == can1RxQueueHandle) 
          || (NULL == can2RxQueueHandle)
          || (NULL == canSpeedQueueHandle))
    {
      status = RV_FAILURE;
    }else
    {
      status = RV_SUCCESS;
    }

  } while (0);
  
  return status;
}

static void can_queue_deinit(void)
{
  static bool is_deinit = false;

  do
  {
    if (is_deinit)
    {
      break;
    }

    is_deinit = true;
    vQueueDelete(canTxQueueHandle);
    vQueueDelete(can1RxQueueHandle);
    vQueueDelete(can2RxQueueHandle);
    vQueueDelete(canSpeedQueueHandle);

  } while (0);
  
}

RV_t init_can_speed(void)
{
  RV_t status = RV_FAILURE;

  status = flash_get_can_speed(CAN_1, &can_1_setting);
  status |= flash_get_can_speed(CAN_2, &can_2_setting);

  return status;
}

RV_t can_data_xmtr_init(void)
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
    status = can_queue_init();

    for (size_t i = 0; i < CAN_SPEED_MAX_VAL; i++)
    {
      if (can_speed_settings[i].speed == can_1_setting.can_speed)
      {
        can_1_init_with_speed(can_speed_settings[i]);
        status = RV_SUCCESS;
        break;
      }
    }
    
    for (size_t i = 0; i < CAN_SPEED_MAX_VAL; i++)
    {
      if (can_speed_settings[i].speed == can_2_setting.can_speed)
      {
        can_2_init_with_speed(can_speed_settings[i]);
        status = RV_SUCCESS;
        break;
      }
    }

  } while (0);
  
  return status;
}

RV_t can_data_xmtr_deinit(void)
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
    status |= HAL_CAN_DeInit(&hcan1);
    status |= HAL_CAN_DeInit(&hcan2);
    can_queue_deinit();
    
  } while (0);
  
  return status;
}

RV_t can_data_xmtr_send(can_data_t tx_data)
{
  RV_t status;
  status = set_msg_to_queue(get_canTxQueueHandler(), &tx_data, CAN_QUEUE_MSG_PRIOR, CAN_TX_QUEUE_MSG_TIMEOUT);
  return status;
}

RV_t get_msg_from_queue(osMessageQueueId_t mq_id, void *msg_ptr, uint8_t *msg_prio, uint32_t timeout)
{
  RV_t status;
  assert_param(msg_ptr);

	status = osMessageQueueGet(mq_id, msg_ptr, msg_prio, timeout);
  return status;
}

RV_t set_msg_to_queue(osMessageQueueId_t mq_id, const void *msg_ptr, uint8_t msg_prio, uint32_t timeout)
{
  RV_t status;
  assert_param(msg_ptr);

	status = osMessageQueuePut(mq_id, msg_ptr, msg_prio, timeout);
  return status;
}

RV_t can_transmite_message(CAN_HandleTypeDef *hcan, const CAN_TxHeaderTypeDef *pHeader,const uint8_t aData[], uint32_t *pTxMailbox)
{
  RV_t status;
  assert_param(aData);
  assert_param(pHeader);
  assert_param(hcan);

  status = HAL_CAN_AddTxMessage(hcan, pHeader, aData, pTxMailbox);
  return status;
}

uint32_t get_tx_mailboxes_level(const CAN_HandleTypeDef *hcan)
{
  uint32_t level = 0;
  assert_param(hcan);

  level = HAL_CAN_GetTxMailboxesFreeLevel(hcan);
  return level;
}

static void can_1_init_with_speed(can_speed_settings_t speed_setting)
{
 /* USER CODE BEGIN CAN1_Init 0 */

  /* USER CODE END CAN1_Init 0 */

  /* USER CODE BEGIN CAN1_Init 1 */

  /* USER CODE END CAN1_Init 1 */
  hcan1.Instance = CAN1;
  hcan1.Init.Prescaler = speed_setting.prescaler;
  hcan1.Init.Mode = CAN_MODE_NORMAL;
  hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan1.Init.TimeSeg1 = speed_setting.time_seg_1;
  hcan1.Init.TimeSeg2 = speed_setting.time_seg_2;
  hcan1.Init.TimeTriggeredMode = DISABLE;
  hcan1.Init.AutoBusOff = DISABLE;
  hcan1.Init.AutoWakeUp = DISABLE;
  hcan1.Init.AutoRetransmission = DISABLE;
  hcan1.Init.ReceiveFifoLocked = DISABLE;
  hcan1.Init.TransmitFifoPriority = DISABLE;
  if (HAL_CAN_Init(&hcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN1_Init 2 */

  CAN_FilterTypeDef hcan1_filter;

  hcan1_filter.FilterIdHigh = 4;
  hcan1_filter.FilterIdLow = 2;
  hcan1_filter.FilterMaskIdHigh = 0x0000;
  hcan1_filter.FilterMaskIdLow = 0x0000;
  hcan1_filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  hcan1_filter.FilterBank = 0;
  hcan1_filter.FilterMode = CAN_FILTERMODE_IDMASK;
  hcan1_filter.FilterScale = CAN_FILTERSCALE_32BIT;
  hcan1_filter.FilterActivation = CAN_FILTER_ENABLE;
  hcan1_filter.SlaveStartFilterBank = 14;

  if (HAL_CAN_ConfigFilter(&hcan1, &hcan1_filter) != HAL_OK) {
    Error_Handler();
  }

	/* Start the CAN peripheral */
	if (HAL_CAN_Start(&hcan1) != HAL_OK)
	{
	  Error_Handler();
	}
  
  /* Activated CAN RX notification */
	if (HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
	{
		Error_Handler();
	}
  /* USER CODE END CAN1_Init 2 */

}
/* CAN2 init function */
static void can_2_init_with_speed(can_speed_settings_t speed_setting)
{
 /* USER CODE BEGIN CAN2_Init 0 */

  /* USER CODE END CAN2_Init 0 */

  /* USER CODE BEGIN CAN2_Init 1 */

  /* USER CODE END CAN2_Init 1 */
  hcan2.Instance = CAN2;
  hcan2.Init.Prescaler = speed_setting.prescaler;
  hcan2.Init.Mode = CAN_MODE_NORMAL;
  hcan2.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan2.Init.TimeSeg1 = speed_setting.time_seg_1;
  hcan2.Init.TimeSeg2 = speed_setting.time_seg_2;
  hcan2.Init.TimeTriggeredMode = DISABLE;
  hcan2.Init.AutoBusOff = DISABLE;
  hcan2.Init.AutoWakeUp = DISABLE;
  hcan2.Init.AutoRetransmission = DISABLE;
  hcan2.Init.ReceiveFifoLocked = DISABLE;
  hcan2.Init.TransmitFifoPriority = DISABLE;
  if (HAL_CAN_Init(&hcan2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN2_Init 2 */
  CAN_FilterTypeDef hcan2_filter;

  hcan2_filter.FilterIdHigh = 4;
  hcan2_filter.FilterIdLow = 2;
  hcan2_filter.FilterMaskIdHigh = 0x0000;
  hcan2_filter.FilterMaskIdLow = 0x0000;
  hcan2_filter.FilterFIFOAssignment = CAN_FILTER_FIFO1;
  hcan2_filter.FilterBank = 14;
  hcan2_filter.FilterMode = CAN_FILTERMODE_IDMASK;
  hcan2_filter.FilterScale = CAN_FILTERSCALE_32BIT;
  hcan2_filter.FilterActivation = CAN_FILTER_ENABLE;
  hcan2_filter.SlaveStartFilterBank = 14; // TODO: must be retested this config
  //hcan2_filter.SlaveStartFilterBank = 14;
  
  if (HAL_CAN_ConfigFilter(&hcan2, &hcan2_filter) != HAL_OK) {
    Error_Handler();
  }

	/* Start the CAN peripheral */
	if (HAL_CAN_Start(&hcan2) != HAL_OK)
	{
	  Error_Handler();
	}
  
  /* Activated CAN RX notification */
	if (HAL_CAN_ActivateNotification(&hcan2, CAN_IT_RX_FIFO1_MSG_PENDING) != HAL_OK)
	{
		Error_Handler();
	}
  /* USER CODE END CAN2_Init 2 */

}

static RV_t flash_set_can_speed(can_settings_t *can_setting)
{
  RV_t status = RV_FAILURE;
  can_settings_t can_set[2] = {0};
  qspi_data_t data = {0};

  status = qspi_mngr_get_data((uint8_t*)can_set, FLASH_ADDR_CAN_SPEED, sizeof(can_set));

  if (RV_SUCCESS == status)
  {
    switch (can_setting->can_id)
    {
    case CAN_1:
      sdrammemcpy(&can_set[0], can_setting, sizeof(can_settings_t));
      break;

    case CAN_2:
      sdrammemcpy(&can_set[1], can_setting, sizeof(can_settings_t));
      break;

    default:
      break;
    }
  }
  
  data.len = sizeof(can_set);
  data.data = (uint8_t*)can_set;
  data.address = FLASH_ADDR_CAN_SPEED;
  //xQueueSend(qspiQueueHandle, &data, pdMS_TO_TICKS(100));
  status = qspi_mngr_set_data(&data);

  return status;
}

static RV_t flash_get_can_speed(can_number_t can_id, can_settings_t *can_setting)
{
  RV_t status = RV_FAILURE;
  static can_settings_t can_set[CAN_MAX_VAL - 1] = {0};
 
  status = qspi_mngr_get_data((uint8_t*)can_set, FLASH_ADDR_CAN_SPEED, sizeof(can_set));

  if (RV_SUCCESS == status)
  {
    switch (can_id)
    {
    case CAN_1:
      sdrammemcpy(can_setting, &can_set[0], sizeof(can_settings_t));
      if(RV_SUCCESS != can_check_speed_setting(can_setting->can_speed))
      {
    	  can_setting->can_id = CAN_1;
        can_setting->can_speed = CAN1_SPEED_DEF;
      }
      break;

    case CAN_2:
      sdrammemcpy(can_setting, &can_set[1], sizeof(can_settings_t));
      if(RV_SUCCESS != can_check_speed_setting(can_setting->can_speed))
      {
        can_setting->can_id = CAN_2;
        can_setting->can_speed = CAN2_SPEED_DEF;
      }
      break;

    default:
      status = RV_FAILURE;
      break;
    }
  }
  return status;
}

RV_t can_set_speed(can_settings_t can_setting)
{
  RV_t status = RV_FAILURE;

  switch (can_setting.can_id)
  {
  case CAN_1:

    for (size_t i = 0; i < CAN_SPEED_MAX_VAL; i++)
    {
      if (can_speed_settings[i].speed == can_setting.can_speed)
      {
    	HAL_CAN_DeInit(&hcan1);
        can_1_init_with_speed(can_speed_settings[i]);
        sdrammemcpy(&can_1_setting, &can_setting, sizeof(can_settings_t));
        status = RV_SUCCESS;
        break;
      }
    }
    break;

  case CAN_2:

    for (size_t i = 0; i < CAN_SPEED_MAX_VAL; i++)
    {
      if (can_speed_settings[i].speed == can_setting.can_speed)
      {
    	HAL_CAN_DeInit(&hcan2);
        can_2_init_with_speed(can_speed_settings[i]);
        sdrammemcpy(&can_2_setting, &can_setting, sizeof(can_settings_t));
        status = RV_SUCCESS;
        break;
      }
    }
    break;

  default:
    status = RV_FAILURE;
    break;
  }
  
  if(RV_SUCCESS == status)
  {
	  flash_set_can_speed(&can_setting);
  }


  return status;
}

RV_t can_check_speed_setting(uint16_t can_speed)
{
  RV_t status = RV_FAILURE;

  for (size_t i = 0; i < CAN_SPEED_MAX_VAL; i++)
  {
    if (can_speed_settings[i].speed == can_speed)
    {
      status = RV_SUCCESS;
      break;
    }
  }
  return status;
}

RV_t can_get_speed(can_settings_t *can_setting)
{
  RV_t status = RV_FAILURE;
  assert_param(can_setting);

  switch (can_setting->can_id)
  {
  case CAN_1:
    can_setting->can_speed = can_1_setting.can_speed;
    status = RV_SUCCESS;
    break;

  case CAN_2:
    can_setting->can_speed = can_2_setting.can_speed;
    status = RV_SUCCESS;
    break;

  default:
    break;
  }

  return status;
}
/* USER CODE END 1 */
