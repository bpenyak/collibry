#ifndef _LTE_GPS_COMMUNICATION_
#define _LTE_GPS_COMMUNICATION_
#include "main.h"
#include "stm32f7xx_hal.h"
#include "usart.h"
#include "stdbool.h"
#include "stdint.h"

#define USART_TASK_STACK_SIZE  (1024 * 4)
#define USART_TASK_PRIORITY    (osPriority_t) osPriorityLow
#define USART_TASK_NAME        "usart_rxTask"
#define RX_BUFFER_SIZE	       100 * 2

#define DEFAULT_BOUDRATE       115200
#define FAST_BOUDRATE          115200//115200//230400//460800//921600

#define UART_AT_RX_DEFAULT_TIMEOUT   1000

//#define RX_BUFFER_SIZE	       160

typedef enum
{
  UART_RX_BUF_AT = 0,
  UART_RX_BUF_PPP,

  UART_RX_BUF_COUNT
} uart_rx_buf_type_t;

typedef struct recv_buff_cmd
{
  uint16_t lengh_buff;
  uint8_t data_buff[RX_BUFFER_SIZE];
} recv_buff_cmd_t;

void lte_gps_comm_init(void);

bool usart_send(uint8_t* bArray, int size_bArray);
uint16_t usart_recv_ppp(uint8_t* bArray, uint16_t maxLength);
uint16_t usart_recv_at(char *resp_buff, const char *terminator, uint32_t timeout);
void usart_switch_rx_buf(uart_rx_buf_type_t buf_type);
void lte_gps_uart_ll_rx_cb(UART_HandleTypeDef *huart);
void lte_gps_uart_ll_tx_cb(UART_HandleTypeDef *huart);
void usart_change_boudrate(uint32_t baudrate);
// void suspend_usart_task(void);
// void resume_usart_task(void);
// void start_uart_dma(void);

#endif /* _LTE_GPS_COMMUNICATION_ */
