#include "FreeRTOS.h"
#include "lte_gps_communication.h"
#include "main.h"
#include "cmsis_os.h"
#include "queue.h"
#include "string.h"
#include "stream_buffer.h" 
#include "logs.h"

#define LTE_GPS_COM    "LGCM"

#define TIMEOUT_MS     1000
#define BUFF_GET_SIZE  2048

#define PPP_STREAM_BUF_SIZE   2048
#define AT_STREAM_BUF_SIZE    2048

#define UART_TX_TIMEOUT       200
#define UART_PPP_RX_TIMEOUT   200
#define UART_AT_RX_TIMEOUT    200

static StreamBufferHandle_t ppp_stream_buffer_handle = NULL;
static StreamBufferHandle_t at_stream_buffer_handle = NULL;

static uart_rx_buf_type_t uart_rx_buf_type = UART_RX_BUF_AT;

extern UART_HandleTypeDef huart2;

void lte_gps_uart_ll_rx_cb(UART_HandleTypeDef *huart) 
{
    StreamBufferHandle_t stream_handle = NULL;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    size_t xBytesSent;

    uint8_t rx_data;
    HAL_UART_Receive_IT(&huart2, &rx_data, 1); 

    if (UART_RX_BUF_AT == uart_rx_buf_type)
    {
        stream_handle = at_stream_buffer_handle;
    }
    else if (UART_RX_BUF_PPP == uart_rx_buf_type)
    {
        stream_handle = ppp_stream_buffer_handle;
    }

    if (NULL != stream_handle)
    {
        /* Attempt to send the string to the stream buffer. */
        xBytesSent = xStreamBufferSendFromISR( stream_handle,
                                              ( void * ) &rx_data,
                                              1, // we always feeding the streambuffer with 1 byte
                                              &xHigherPriorityTaskWoken );

        if(xBytesSent != 1)
        {
            /* There was not enough free space in the stream buffer */
            while (1);
        }

        /* If xHigherPriorityTaskWoken was set to pdTRUE inside
        xStreamBufferSendFromISR() then a task that has a priority above the
        priority of the currently executing task was unblocked and a context
        switch should be performed to ensure the ISR returns to the unblocked
        task.  In most FreeRTOS ports this is done by simply passing
        xHigherPriorityTaskWoken into taskYIELD_FROM_ISR(), which will test the
        variables value, and perform the context switch if necessary.  Check the
        documentation for the port in use for port specific instructions. */
        portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
    }
    else
    {
        // Invalid stream buffer handle
        while (1);
    }
}

void lte_gps_comm_init(void)
{
    ppp_stream_buffer_handle = xStreamBufferCreate(PPP_STREAM_BUF_SIZE, 1);
    if (NULL == ppp_stream_buffer_handle)
    {
        DBG_ERR(LTE_GPS_COM, "Unable to create ppp_stream_buffer_handle");
    }

    at_stream_buffer_handle = xStreamBufferCreate(AT_STREAM_BUF_SIZE, 1);
    if (NULL == at_stream_buffer_handle)
    {
        DBG_ERR(LTE_GPS_COM, "Unable to create at_stream_buffer_handle");
    }

    // temporarly Rx buffer to trigger an interrupt
    uint8_t rx_buf_tmp;

    HAL_UART_Receive_IT(&huart2, &rx_buf_tmp, 1);
}

bool usart_send(uint8_t* bArray, int size_bArray)
{
  HAL_StatusTypeDef status;
  bool ret_val;
  
  status = HAL_UART_Transmit(&huart2, bArray, size_bArray, UART_TX_TIMEOUT);

  if (HAL_OK == status)
  {
    ret_val = true;
  }
  else
  {
    ret_val = false;
  }

  return ret_val;
}

uint16_t usart_recv_ppp(uint8_t* bArray, uint16_t maxLength)
{
  uint16_t length = 0;

  if (xStreamBufferBytesAvailable(ppp_stream_buffer_handle))
  {
    length = xStreamBufferReceive(ppp_stream_buffer_handle, bArray, maxLength, UART_PPP_RX_TIMEOUT);
  }

  return length;
}

uint16_t usart_recv_at(char *resp_buff)
{
    //TODO: add assert for -> if (resp_buff == NULL)
    
    bool waiting_flag = false;
    uint16_t recv_data_len = 0;

    while (1)
    {
        if (xStreamBufferBytesAvailable(at_stream_buffer_handle))
        {
            // TODO: replace 200 with define
            recv_data_len += xStreamBufferReceive(at_stream_buffer_handle, (resp_buff + recv_data_len), 200, UART_AT_RX_TIMEOUT);
            waiting_flag = true;
        }
        else
        {
            if (true == waiting_flag)
            {
                vTaskDelay(UART_AT_RX_TIMEOUT);
                waiting_flag = false;
            }
            else
            {
                // Timeout occurred. We received everything we could.
                break;
            }
        }
    }

    return recv_data_len;
}

void usart_switch_rx_buf(uart_rx_buf_type_t buf_type)
{
    // TODO: add assert to validate buf_type

    uart_rx_buf_type = buf_type;
}
#if 0
// There is no need in these functions anymore
HAL_StatusTypeDef get_at_answer(char *resp_buff, uint16_t *resp_buff_size)
{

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
#endif
