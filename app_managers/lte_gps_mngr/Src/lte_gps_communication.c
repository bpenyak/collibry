#include "FreeRTOS.h"
#include "lte_gps_communication.h"
#include "main.h"
#include "cmsis_os.h"
#include "queue.h"
#include "string.h"
#include "stream_buffer.h" 
#include "lte_gps_control.h"
#include "logs.h"
#include "semphr.h"

#define LTE_GPS_COM                 "LGCM"

#define TIMEOUT_MS                  1000
#define BUFF_GET_SIZE               2048

#define PPP_STREAM_BUF_SIZE         2048
#define AT_STREAM_BUF_SIZE          2048

#define UART_TX_TIMEOUT             2000
#define UART_PPP_RX_TIMEOUT         200
#define UART_AT_RX_MIN_DELAY        1
#define UART_BAUDRATE_CFG_DELAY     20

#define PPP_START_STOP_BYTE         0x7E //byte for check start ppp packet and stop

typedef enum
{
    START_STATE = 1,
    STOP_STATE,
    WAIT_STATE,
    IDLE_STATE,
} uart_rx_state;

static uint8_t uart_rx_data;

static StreamBufferHandle_t ppp_stream_buffer_handle = NULL;
static StreamBufferHandle_t at_stream_buffer_handle = NULL;

static uart_rx_buf_type_t uart_rx_buf_type = UART_RX_BUF_AT;

extern UART_HandleTypeDef huart2;
bool g_flag_protect_switch_mode = true;

static SemaphoreHandle_t uart_access_sem;
static SemaphoreHandle_t uart_tx_done_sem;

static bool uart_access_semaphore_init(void)
{
  bool status = true;

  uart_access_sem = xSemaphoreCreateMutex();

  uart_tx_done_sem = xSemaphoreCreateBinary();

  if ((NULL == uart_access_sem) || (NULL == uart_tx_done_sem))
  {
    status = false;
  }

  return status;
}

static bool send_permission_take(void)
{
  bool status = false;
  if (NULL != uart_access_sem)
  {
    if (xSemaphoreTake( uart_access_sem, ( TickType_t ) portMAX_DELAY ) == pdTRUE)
    {
      status = true;
    }
    else
    {
      status = false;
    }
  }
  return status;
}

static void send_permission_release(void)
{
  if (NULL != uart_access_sem)
  {
	xSemaphoreGive( uart_access_sem );
  }
}

void lte_gps_uart_ll_rx_cb(UART_HandleTypeDef *huart) 
{
    StreamBufferHandle_t stream_handle = NULL;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    
    HAL_UART_Receive_IT(&huart2, &uart_rx_data, 1); 
    
    static uart_rx_state state = IDLE_STATE;
    static TickType_t count_time = 0;

    if(PPP_START_STOP_BYTE == uart_rx_data)
    {
        if(WAIT_STATE == state)
        {
            state = STOP_STATE;
        }
        else
        {
            state = START_STATE;
        }
    }
    else if ((WAIT_STATE != state) && (START_STATE != state))
    {
        state = IDLE_STATE;
    }

    switch(state)
    {
        case START_STATE:
            g_flag_protect_switch_mode = false;
            stream_handle = ppp_stream_buffer_handle;
            state = WAIT_STATE;
            //start timeout
            count_time = xTaskGetTickCountFromISR();
            if (NULL != stream_handle)
            {
                // Receive one byte in interrupt mode
                xStreamBufferSendFromISR(stream_handle,( void * ) &uart_rx_data, 1, &xHigherPriorityTaskWoken);
                portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
                return;
            }
            break;
        case STOP_STATE:
            stream_handle = ppp_stream_buffer_handle;
            //stop timeout
            if (NULL != stream_handle)
            {
                // Receive one byte in interrupt mode
                xStreamBufferSendFromISR(stream_handle,( void * ) &uart_rx_data, 1, &xHigherPriorityTaskWoken);
                portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
                g_flag_protect_switch_mode = true;
                return;
            }
            break;
        case WAIT_STATE:
            if((count_time + 500) < xTaskGetTickCountFromISR())
            {
                count_time = 0;
                state = IDLE_STATE;
                g_flag_protect_switch_mode = true;
                break;
            }
            stream_handle = ppp_stream_buffer_handle;
            if (NULL != stream_handle)
            {
                // Receive one byte in interrupt mode
                xStreamBufferSendFromISR(stream_handle,( void * ) &uart_rx_data, 1, &xHigherPriorityTaskWoken);
                portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
                return;
            }
            break;
        case IDLE_STATE:
            break;
        default:
            break;
    }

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
        // Receive one byte in interrupt mode
        xStreamBufferSendFromISR(stream_handle,( void * ) &uart_rx_data, 1, &xHigherPriorityTaskWoken);
        portEND_SWITCHING_ISR(xHigherPriorityTaskWoken); 
    }
    else
    {
        // Invalid stream buffer handle
        while (1);
    }
}

void lte_gps_uart_ll_tx_cb(UART_HandleTypeDef *huart)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    xSemaphoreGiveFromISR(uart_tx_done_sem, &xHigherPriorityTaskWoken);

    portYIELD_FROM_ISR( xHigherPriorityTaskWoken );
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
    
    uart_access_semaphore_init();

    HAL_UART_Receive_IT(&huart2, &uart_rx_data, 1);
}

bool usart_send(uint8_t* bArray, int size_bArray)
{
    bool ret_val = true;
    int bytes_to_send = size_bArray;
    int size = 0;

	if(send_permission_take())
	{
        while (bytes_to_send > 0)
        {
            if (bytes_to_send >= 512)
            {
                size = 512;
            }
            else
            {
                size = bytes_to_send;
            }

            HAL_UART_Transmit_IT(&huart2, bArray, size);

            xSemaphoreTake(uart_tx_done_sem, portMAX_DELAY);

            bArray += size;
            bytes_to_send -= size;
        }

        send_permission_release();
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

uint16_t usart_recv_at(char *resp_buff, const char *terminator, uint32_t timeout)
{
    // TODO: add assert for -> if (resp_buff == NULL)

    uint16_t timeout_counter = 0;
    uint16_t recv_data_len = 0;

    // workaround to avoid clearing USART_CR1_RXNEIE by some error
    HAL_UART_Receive_IT(&huart2, &uart_rx_data, 1);

    while (timeout_counter < timeout)
    {
        vTaskDelay(UART_AT_RX_MIN_DELAY);

        if (xStreamBufferBytesAvailable(at_stream_buffer_handle))
        {
            recv_data_len += xStreamBufferReceive(at_stream_buffer_handle, (resp_buff + recv_data_len),
                    MAX_MESSAGE_LENGTH - recv_data_len, 0);

            if (strstr(resp_buff, terminator) != NULL)
            {
                break;
            }
        }

        timeout_counter ++;
    }

    if (timeout_counter >= timeout)
    {
        recv_data_len = 0;
    }

    return recv_data_len;
}

void usart_switch_rx_buf(uart_rx_buf_type_t buf_type)
{
    // TODO: add assert to validate buf_type

    uart_rx_buf_type = buf_type;
}

void usart_change_boudrate(uint32_t baudrate)
{
    osDelay(UART_BAUDRATE_CFG_DELAY);
    HAL_UART_Abort(&huart2);
    HAL_UART_AbortTransmit(&huart2);
    HAL_UART_AbortReceive(&huart2);
    HAL_UART_Abort_IT(&huart2);
    HAL_UART_AbortTransmit_IT(&huart2);
    HAL_UART_DeInit(&huart2);
    HAL_UART_AbortReceive_IT(&huart2);

    osDelay(UART_BAUDRATE_CFG_DELAY);
    huart2.Init.BaudRate = baudrate;
    huart2.Instance = USART2;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;

    osDelay(UART_BAUDRATE_CFG_DELAY);
    if (HAL_UART_Init(&huart2) != HAL_OK)
    {
        Error_Handler();
    }

    osDelay(UART_BAUDRATE_CFG_DELAY);
    if (HAL_UART_Receive_IT(&huart2, &uart_rx_data, 1) != HAL_OK) {
        Error_Handler();
    }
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
