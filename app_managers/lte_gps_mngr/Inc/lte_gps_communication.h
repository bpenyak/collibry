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
//#define RX_BUFFER_SIZE	       160

typedef struct recv_buff_cmd
{
  uint16_t lengh_buff;
  uint8_t data_buff[RX_BUFFER_SIZE];
} recv_buff_cmd_t;

void lte_at_cmd_init(void);
HAL_StatusTypeDef get_at_answer(char *resp_buff, uint16_t *resp_buff_size);
void usart_open(UART_HandleTypeDef * Huart);
void usart_close(UART_HandleTypeDef * Huart);
bool usart_send(uint8_t* bArray, int size_bArray);
uint16_t usart_recv(uint8_t* bArray, uint16_t maxLength);
void usart_rxTask(void * argument);
HAL_StatusTypeDef send_at_command(const char* at_cmd, uint16_t len_cmd);
void suspend_usart_task(void);
void resume_usart_task(void);
void start_uart_dma(void);

#endif /* _LTE_GPS_COMMUNICATION_ */
