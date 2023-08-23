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

#define CLI_TASK_STACK_SIZE  (1024 * 3)
#define CLI_TASK_PRIORITY    (osPriority_t) osPriorityLow
#define CLI_TASK_NAME        "cli_task"


RV_t cli_mngr_init(void);
void cli_Task(void *argument);
void cli_uart_ll_rx_cb(UART_HandleTypeDef *huart);
RV_t cli_data_record_handler(data_record_t data_record);
void set_cli_datarecord_view_permission(bool permission);

#ifdef __cplusplus
}
#endif

#endif /* __CLI_MNGR_H__ */
