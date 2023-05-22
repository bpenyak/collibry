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
/* define functions prototypes*/

static RV_t can_queue_init(void);
static void can_queue_deinit(void);
static can_speed_settings_t can_speed_settings[CAN_SPEED_MAX_VAL] = {
        CAN_SPEED_SETTINGS_INIT(120, CAN_BS1_4TQ, CAN_BS2_4TQ), //50kb
        CAN_SPEED_SETTINGS_INIT(75, CAN_BS1_4TQ, CAN_BS2_4TQ),  //80kb
        CAN_SPEED_SETTINGS_INIT(60, CAN_BS1_4TQ, CAN_BS2_4TQ),  //100kb
        CAN_SPEED_SETTINGS_INIT(48, CAN_BS1_4TQ, CAN_BS2_4TQ),  //125kb
        CAN_SPEED_SETTINGS_INIT(40, CAN_BS1_4TQ, CAN_BS2_4TQ),  //150kb
        CAN_SPEED_SETTINGS_INIT(103, CAN_BS1_1TQ, CAN_BS2_1TQ), //175kb 	//  174757kbps - need to testing
        CAN_SPEED_SETTINGS_INIT(30, CAN_BS1_4TQ, CAN_BS2_4TQ),  //200kb
        CAN_SPEED_SETTINGS_INIT(30, CAN_BS1_3TQ, CAN_BS2_4TQ),  //225kb
        CAN_SPEED_SETTINGS_INIT(24, CAN_BS1_4TQ, CAN_BS2_4TQ),  //250kb
        CAN_SPEED_SETTINGS_INIT(49, CAN_BS1_1TQ, CAN_BS2_2TQ),  //275kb   //  275510kbps - need to testing
        CAN_SPEED_SETTINGS_INIT(20, CAN_BS1_4TQ, CAN_BS2_4TQ),  //300kb
        CAN_SPEED_SETTINGS_INIT(12, CAN_BS1_4TQ, CAN_BS2_4TQ),  //500kb
        CAN_SPEED_SETTINGS_INIT(6, CAN_BS1_4TQ, CAN_BS2_4TQ),   //1000kb
};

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

/* Definitions for CAN_1_OTW RX queue*/
const osMessageQueueAttr_t canOTWRxQueue_attributes = {
  .name = "canOTWRxQueue"
};

static osMessageQueueId_t canOTWRxQueueHandle;

osMessageQueueId_t get_canOTWRxQueueHandler(void)
{
  return canOTWRxQueueHandle;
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
    if ((CAN_1_ID_START <= RxHeader.StdId) && (CAN_1_ID_END >= RxHeader.StdId))
    {
      can_rx_data.can_id = CAN_1;
      can_rx_data.msg_id = RxHeader.StdId;
      can_rx_data.msg_len = RxHeader.DLC;

      for (size_t i = 0; i < RxHeader.DLC; i++)
      {
        can_rx_data.msg_data[i] = RxData[i];
      }

      get_datetime(&datetime);
      memcpy(&can_rx_data.datetime, &datetime, sizeof(rtc_datetime_t));

      can_rx_data.epoch_time = RTC_ToEpoch(&datetime.time, &datetime.date);
      xQueueSendToFrontFromISR(get_can1RxQueueHandler(), &can_rx_data, &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
    }  
    if (OTW_RESPONCE_ID == RxHeader.StdId)
    {
      can_rx_data.can_id = CAN_1;
      can_rx_data.msg_id = RxHeader.StdId;
      can_rx_data.msg_len = RxHeader.DLC;

      for (size_t i = 0; i < RxHeader.DLC; i++)
      {
        can_rx_data.msg_data[i] = RxData[i];
      }

      get_datetime(&datetime);
      memcpy(&can_rx_data.datetime, &datetime, sizeof(rtc_datetime_t));

      can_rx_data.epoch_time = RTC_ToEpoch(&datetime.time, &datetime.date);
      xQueueSendToFrontFromISR(get_canOTWRxQueueHandler(), &can_rx_data, &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);    
    }
  }
  else
  {
    Error_Handler();
  }
}

void HAL_CAN_RxFifo1MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
	  can_data_t            can_rx_data = {0};
	  CAN_RxHeaderTypeDef   RxHeader;
	  uint8_t               RxData[CAN_MAX_DATA_LEN] = {0};
    BaseType_t            xHigherPriorityTaskWoken = pdFALSE;
    rtc_datetime_t        datetime = {0};

  /* TODO: add CAN 2 RX functionals */

  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO1, &RxHeader, RxData) == HAL_OK)
  {
    if ((CAN_2_ID_START <= RxHeader.StdId) && (CAN_2_ID_END >= RxHeader.StdId))
    {
      can_rx_data.can_id = CAN_2;
      can_rx_data.msg_id = RxHeader.StdId;
      can_rx_data.msg_len = RxHeader.DLC;

      for (size_t i = 0; i < RxHeader.DLC; i++)
      {
        can_rx_data.msg_data[i] = RxData[i];
      }

      get_datetime(&datetime);
      memcpy(&can_rx_data.datetime, &datetime, sizeof(rtc_datetime_t));

      can_rx_data.epoch_time = RTC_ToEpoch(&datetime.time, &datetime.date);

      xQueueSendToFrontFromISR(get_can2RxQueueHandler(), &can_rx_data, &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
    }
  }else
  {
    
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
    canOTWRxQueueHandle = osMessageQueueNew (CAN_OTW_RX_QUEUE_LENGHT, sizeof(can_data_t), &canOTWRxQueue_attributes);
  
    if ((NULL == canTxQueueHandle) 
          || (NULL == can1RxQueueHandle) 
          || (NULL == can2RxQueueHandle)
          || (NULL == canSpeedQueueHandle)
          || (NULL == canOTWRxQueueHandle))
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
    vQueueDelete(canOTWRxQueueHandle);

  } while (0);
  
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
    MX_CAN1_Init();
    MX_CAN2_Init();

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

}
/* CAN2 init function */
static void can_2_init_with_speed(can_speed_settings_t speed_setting)
{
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

}

RV_t can_set_speed(can_settings_t can_setting)
{
  RV_t status = RV_FAILURE;

  switch (can_setting.can_id)
  {
  case CAN_1:
    status = HAL_CAN_DeInit(&hcan1);
    can_1_init_with_speed(can_speed_settings[can_setting.speed_seting]);
    break;

  case CAN_2:
    status = HAL_CAN_DeInit(&hcan2);
    can_2_init_with_speed(can_speed_settings[can_setting.speed_seting]);
    break;

  default:
    status = RV_FAILURE;
    break;
  }
  
  return status;
}

/* USER CODE END 1 */
