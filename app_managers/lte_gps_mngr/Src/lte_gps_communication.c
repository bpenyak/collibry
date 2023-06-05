#include "FreeRTOS.h"
#include "lte_gps_communication.h"
#include "main.h"
#include "cmsis_os.h"
#include "queue.h"
#include "string.h"

#define TIMEOUT_MS     1000
#define BUFF_GET_SIZE  2048

xQueueHandle g_qUsart;
osThreadId g_usart_rxTaskHandle;
static UART_HandleTypeDef *g_Huart;
QueueHandle_t recv_queue;
uint8_t rxBuffer[RX_BUFFER_SIZE];
uint16_t rxBufferSize = 0;

/* Definitions for Task */
const osThreadAttr_t usartTask_attributes = {
  .name = USART_TASK_NAME,
  .stack_size = USART_TASK_STACK_SIZE,
  .priority = USART_TASK_PRIORITY,
};

uint8_t bGet[BUFF_GET_SIZE] = {0};
uint16_t g_tail = 0;

void start_uart_dma(void)
{
  HAL_UART_Receive_DMA(&huart2, bGet, BUFF_GET_SIZE);
}

void usart_open(UART_HandleTypeDef * Huart)
{
  g_Huart = Huart;
  g_qUsart = xQueueCreate( BUFF_GET_SIZE, sizeof( unsigned char ) );
  g_usart_rxTaskHandle = osThreadNew(usart_rxTask, NULL, &usartTask_attributes);
  start_uart_dma();
}

void suspend_usart_task(void){
  HAL_UART_DMAPause(&huart2);
  vTaskSuspend(g_usart_rxTaskHandle);
}

void resume_usart_task(void){
  vTaskResume(g_usart_rxTaskHandle);
  HAL_UART_DMAResume(&huart2);
  start_uart_dma();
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
    osDelay(2); //100
    uint16_t length = BUFF_GET_SIZE - huart2.hdmarx->Instance->NDTR;
    
    while(length - g_tail)
    {
      uint8_t tmp = bGet[g_tail];
      xQueueSendToBack( g_qUsart, &tmp, 50 ); //100
      g_tail++;
      if (g_tail == BUFF_GET_SIZE){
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
    xQueueReceive( g_qUsart, &tmp, 50 );
    bArray[length] = tmp;
    length++;
    if (length >= maxLength){
      break;
    }  
  }
  return length;
}

HAL_StatusTypeDef send_at_command(const char* at_cmd, uint16_t len_cmd) {

  if(at_cmd == NULL){
    return HAL_ERROR;
  };
  HAL_StatusTypeDef sendStatus = HAL_UART_Transmit(&huart2, (uint8_t*)at_cmd, len_cmd, TIMEOUT_MS);

  if (sendStatus != HAL_OK) {
    return sendStatus;
  }
  HAL_UARTEx_ReceiveToIdle_IT(&huart2, rxBuffer, RX_BUFFER_SIZE);

  return sendStatus;
}

HAL_StatusTypeDef get_at_answer(char *resp_buff, uint16_t *resp_buff_size) {

   HAL_StatusTypeDef err = HAL_ERROR;

  if((resp_buff == NULL) || (resp_buff_size == NULL)){
    return HAL_ERROR;
  }
  recv_buff_cmd_t recv_buff;

  memset(recv_buff.data_buff, '\0', RX_BUFFER_SIZE);
  *resp_buff_size = 0;

  if(xQueueReceive( recv_queue, &recv_buff, pdMS_TO_TICKS(1000)) == pdPASS){
    memset(resp_buff, '\0', RX_BUFFER_SIZE);
    memcpy((resp_buff + *resp_buff_size), recv_buff.data_buff, recv_buff.lengh_buff);
    *resp_buff_size += recv_buff.lengh_buff;
    err = HAL_OK;
  }

#if CHECK_ECHO
  osDelay(35); //or disable echo wait for second chank answer

  while( 0 < uxQueueMessagesWaiting(recv_queue) )
  {
    if(xQueueReceive( recv_queue, &recv_buff, pdMS_TO_TICKS(1000)) == pdPASS){
      memcpy((resp_buff + *resp_buff_size), recv_buff.data_buff, recv_buff.lengh_buff);
      *resp_buff_size += recv_buff.lengh_buff;
      err = HAL_OK;
    }
  }
#endif //CHECK_ECHO
  return err;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
  if(huart->Instance == USART2){
#if CHECK_ECHO
    HAL_UARTEx_ReceiveToIdle_IT(&huart2, rxBuffer, RX_BUFFER_SIZE);
#endif //CHECK_ECHO
    recv_buff_cmd_t recv_buff;

    memcpy(&recv_buff.data_buff, rxBuffer, Size);
    recv_buff.lengh_buff = Size;

    xQueueSendFromISR( recv_queue, &recv_buff, NULL);
  }
}

void lte_at_cmd_init(void)
{
  recv_queue = xQueueCreate( 3, sizeof(recv_buff_cmd_t));
}
