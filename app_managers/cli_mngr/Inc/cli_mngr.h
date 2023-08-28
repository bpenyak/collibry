/**
  ******************************************************************************
  * @file    cli.h
  * @brief   This file contains all the function prototypes for
  *          the cli.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CLI_MNGR_H__
#define __CLI_MNGR_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* USER CODE BEGIN Includes */
#include "common_types.h"
#include "cmsis_os.h"
#include "queue.h"
#include "rtc.h"
#include <stdbool.h>
#include "can.h"
#include "can_control_mngr.h"
#include "drs.h"
#include "logs.h"
#include "usart.h"
#include "cli.h"

#define CLI_DBG_LOG_ENABLE 1

#define CLI_BUFF_SIZE 128
#define CLI_RX_QUEUE_LENGHT 100
#define CLI_BUFF_LEN        100

#define CLI_TASK_STACK_SIZE  (1024 * 8)
#define CLI_TASK_PRIORITY    (osPriority_t) osPriorityLow
#define CLI_TASK_NAME        "cli_task"

typedef enum
{
  CLI_NORMAL_MODE = 0,
  CLI_UCC_MODE,
  CLI_URC_MODE,
  CLI_UPK_MODE,
} cli_mngr_mode_t;


RV_t cli_mngr_init(void);
void cli_Task(void *argument);
void cli_uart_ll_rx_cb(UART_HandleTypeDef *huart);
void cli_set_mode(cli_mngr_mode_t mode);
void startFWTx(uint8_t *status);

#ifdef __cplusplus
}
#endif

#endif /* __CLI_MNGR_H__ */
