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

/* Definitions for canTxTask */
const osThreadAttr_t canTxTask_attributes = {
  .name = CAN_TX_TASK_NAME,
  .stack_size = CAN_TX_TASK_STACK_SIZE,
  .priority = CAN_TX_TASK_PRIORITY,
};

osThreadId_t CanTxTaskHandle;

/* Definitions for canRxTask */
const osThreadAttr_t canRxTask_attributes = {
  .name = CAN_RX_TASK_NAME,
  .stack_size = CAN_RX_TASK_STACK_SIZE,
  .priority = CAN_RX_TASK_PRIORITY,
};

osThreadId_t CanRxTaskHandle;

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
  can_data_t            can_rx_data;
  CAN_RxHeaderTypeDef   RxHeader;
  uint8_t               RxData[CAN_MAX_DATA_LEN];
  BaseType_t            xHigherPriorityTaskWoken = pdFALSE;
  rtc_datetime_t        datetime;

  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &RxHeader, RxData) == HAL_OK)
  {
    if ((CAN_1_ID_START <= RxHeader.StdId) && (CAN_1_ID_END >= RxHeader.StdId))
    {
      can_rx_data.canNum = CAN_1;
      can_rx_data.msgId = RxHeader.StdId;
      can_rx_data.msgLen = RxHeader.DLC;

      for (size_t i = 0; i < RxHeader.DLC; i++)
      {
        can_rx_data.msgData[i] = RxData[i];
      }

      get_datetime(&datetime);
      memcpy(&can_rx_data.datetime, &datetime, sizeof(rtc_datetime_t));

      xQueueSendToFrontFromISR(get_can1RxQueueHandler(), &can_rx_data, &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
    }
  }else
  {
    Error_Handler();
  }
}

void HAL_CAN_RxFifo1MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
	  can_data_t            can_rx_data;
	  CAN_RxHeaderTypeDef   RxHeader;
	  uint8_t               RxData[CAN_MAX_DATA_LEN];
    BaseType_t            xHigherPriorityTaskWoken = pdFALSE;
    rtc_datetime_t        datetime;

  /* TODO: add CAN 2 RX functionals */

  if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO1, &RxHeader, RxData) == HAL_OK)
  {
    if ((CAN_2_ID_START <= RxHeader.StdId) && (CAN_2_ID_END >= RxHeader.StdId))
    {
      can_rx_data.canNum = CAN_2;
      can_rx_data.msgId = RxHeader.StdId;
      can_rx_data.msgLen = RxHeader.DLC;

      for (size_t i = 0; i < RxHeader.DLC; i++)
      {
        can_rx_data.msgData[i] = RxData[i];
      }

      get_datetime(&datetime);
      memcpy(&can_rx_data.datetime, &datetime, sizeof(rtc_datetime_t));

      xQueueSendToFrontFromISR(get_can2RxQueueHandler(), &can_rx_data, &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
    }
  }else
  {
    Error_Handler();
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

RV_t can_message_tx(can_data_t tx_data)
{
  RV_t status = RV_FAILURE;
  status = osMessageQueuePut(get_canTxQueueHandler(), &tx_data, CAN_QUEUE_MSG_PRIOR, CAN_TX_QUEUE_MSG_TIMEOUT);
  return status;
}


void canTxTaskHndlr(void *argument)
{
  can_data_t can_tx_data;
  CAN_TxHeaderTypeDef msgHeader;

  for(;;)
  {
	  osStatus_t status = osMessageQueueGet(get_canTxQueueHandler(), &can_tx_data, NULL, CAN_TX_QUEUE_MSG_TIMEOUT);
    if (status == osOK)
    {
      uint8_t msgData[CAN_MAX_DATA_LEN];
      msgHeader.StdId = can_tx_data.msgId;
      msgHeader.DLC = can_tx_data.msgLen;
      msgHeader.TransmitGlobalTime = DISABLE;
      msgHeader.RTR = CAN_RTR_DATA;
      msgHeader.IDE = CAN_ID_STD;
      uint32_t mailBoxNum = CAN_MAILBOX_NUM;
      
      for (uint8_t i = 0; i < can_tx_data.msgLen; i++)
      {
        msgData[i] = can_tx_data.msgData[i];
      }

      switch (can_tx_data.canNum)
      {
      case CAN_1:
        if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan1) != 0)
        {
          HAL_CAN_AddTxMessage(&hcan1, &msgHeader, msgData, &mailBoxNum);
        }
        break;

      case CAN_2:
        if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan2) != 0)
        {
          HAL_CAN_AddTxMessage(&hcan2, &msgHeader, msgData, &mailBoxNum);
        }
        break;

      default:
        break;
      }
    }
    osDelay(10);
  }
  /* USER CODE END */
}


void canRxTaskHndlr(void *argument)
{
  can_data_t can_rx_data;
  osStatus_t status;

  for(;;)
  {
	status = osMessageQueueGet(get_can1RxQueueHandler(), &can_rx_data, NULL, CAN_1_RX_QUEUE_MSG_TIMEOUT);
    if (status == osOK)
    {
      // TODO: CAN 1 receiving logick
      /* for testing */
      HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
      /* end test */
    }

    status = osMessageQueueGet(get_can2RxQueueHandler(), &can_rx_data, NULL, CAN_2_RX_QUEUE_MSG_TIMEOUT);
    if (status == osOK)
    {
      // TODO: CAN 2 receiving logick
      /* for testing */
      HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
      /* end test */
    }
  osDelay(10);
  }
}

void CAN_init_queue(void)
{
  canTxQueueHandle = osMessageQueueNew (CAN_TX_QUEUE_LENGHT, sizeof(can_data_t), &canTxQueue_attributes);
  can1RxQueueHandle = osMessageQueueNew (CAN_1_RX_QUEUE_LENGHT, sizeof(can_data_t), &can1RxQueue_attributes);
  can2RxQueueHandle = osMessageQueueNew (CAN_2_RX_QUEUE_LENGHT, sizeof(can_data_t), &can2RxQueue_attributes);
}
/* USER CODE END 1 */
