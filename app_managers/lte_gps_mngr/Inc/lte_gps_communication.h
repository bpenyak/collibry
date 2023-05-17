#ifndef _LTE_GPS_COMMUNICATION_
#define _LTE_GPS_COMMUNICATION_
#include "main.h"
#include "stm32f7xx_hal.h"
#include "usart.h"
#include "stdbool.h"

#define USART_TASK_STACK_SIZE  (1024 * 2)
#define USART_TASK_PRIORITY    (osPriority_t) osPriorityLow
#define USART_TASK_NAME        "usart_rxTask"

void usart_open(UART_HandleTypeDef * Huart);
void usart_close(UART_HandleTypeDef * Huart);
bool usart_send(uint8_t* bArray, int size_bArray);
uint16_t usart_recv(uint8_t* bArray, uint16_t maxLength);
void usart_rxTask(void * argument);

#endif /* _LTE_GPS_COMMUNICATION_ */
