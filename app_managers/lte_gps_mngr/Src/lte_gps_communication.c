#include "FreeRTOS.h"
#include "lte_gps_communication.h"
#include "main.h"
#include "cmsis_os.h"
#include "queue.h"

#define Q_USART_SIZE 2048

xQueueHandle g_qUsart;
osThreadId g_usart_rxTaskHandle;
static UART_HandleTypeDef *g_Huart;

/* Definitions for Task */
const osThreadAttr_t usartTask_attributes = {
  .name = USART_TASK_NAME,
  .stack_size = USART_TASK_STACK_SIZE,
  .priority = USART_TASK_PRIORITY,
};

uint8_t bGet[Q_USART_SIZE] = {0};
uint16_t g_tail = 0;

void usart_open(UART_HandleTypeDef * Huart)
{
  g_Huart = Huart;
  g_qUsart = xQueueCreate( Q_USART_SIZE, sizeof( unsigned char ) );
  g_usart_rxTaskHandle = osThreadNew(usart_rxTask, NULL, &usartTask_attributes);
  HAL_UART_Receive_DMA(&huart2, bGet, Q_USART_SIZE);
}

void usart_close(UART_HandleTypeDef * Huart)
{
  g_Huart = Huart;
  vQueueDelete( g_qUsart );
  osThreadTerminate(g_usart_rxTaskHandle);
}

void usart_rxTask(void * argument)
{
  for(;;)
  {
    osDelay(50);
    uint16_t length = Q_USART_SIZE - huart2.hdmarx->Instance->NDTR;
    
    while(length - g_tail)
    {
      uint8_t tmp = bGet[g_tail];
      xQueueSendToBack( g_qUsart, &tmp, 100 );
      g_tail++;
      if (g_tail == Q_USART_SIZE){
        g_tail = 0;
	  }
    }
  }
}

bool usart_send(uint8_t* bArray, int size_bArray)
{
  HAL_StatusTypeDef status;
  status = HAL_UART_Transmit_DMA(&huart2, bArray, size_bArray);
  
  while (HAL_UART_GetState(&huart2) != HAL_UART_STATE_READY)
  {
    if (HAL_UART_GetState(&huart2) == HAL_UART_STATE_BUSY_RX){
      break;
	}
    osDelay(1);
  }
  if (status == HAL_OK){
  	return true;
  }	
  return false;
}

uint16_t usart_recv(uint8_t* bArray, uint16_t maxLength)
{
  uint8_t tmp = 0;
  uint16_t length = 0;
  while(uxQueueMessagesWaiting(g_qUsart))
  {
    xQueueReceive( g_qUsart, &tmp, 100 );
    bArray[length] = tmp;
    length++;
    if (length >= maxLength){
      break;
	}  
  }
  
  return length;
}
