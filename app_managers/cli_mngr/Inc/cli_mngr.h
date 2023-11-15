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
#include <stdbool.h>
#include "common_types.h"
#include "cmsis_os.h"
#include "queue.h"
#include "rtc.h"
#include "can.h"
#include "can_control_mngr.h"
#include "drs.h"
#include "logs.h"
#include "usart.h"
#include "cli.h"


#define CLI_DBG_LOG_ENABLE 1
//#define CLI_VIEW_CERT_AFTER_UPLOAD  1

#define CLI_BUFF_SIZE                       1024 * 3
#define CLI_RX_QUEUE_LENGHT                 100
#define CLI_BUFF_LEN                        100
#define CLI_PIN_CODE                        "1234"


#define CLI_TASK_STACK_SIZE                 (1024 * 8)
#define CLI_TASK_PRIORITY                   (osPriority_t) osPriorityLow
#define CLI_TASK_NAME                       "cli_task"
#define CLI_ROOT_START                      "-----BEGIN CERTIFICATE-----"
#define CLI_ROOT_END                        "-----END CERTIFICATE-----"
#define CLI_PK_START                        "-----BEGIN RSA PRIVATE KEY-----"
#define CLI_PK_END                          "-----END RSA PRIVATE KEY-----"
#define CLI_RETURN_TO_NORMAL_MODE_DELAY_MS  20000 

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
void set_exit_from_normal_md_time(uint32_t time);
RV_t cli_cert_validator(uint8_t *cert_data);
RV_t cli_data_record_handler(data_record_t data_record);
void set_cli_datarecord_view_permission(bool permission);

#ifdef __cplusplus
}
#endif

#endif /* __CLI_MNGR_H__ */
