/**
  ******************************************************************************
  * @file    can_comm_otw.h
  * @brief   This file contains all the function prototypes for
  *          the can_comm_otw.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CAN_COMM_OTW_H__
#define __CAN_COMM_OTW_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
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


#define OTW_TASK_STACK_SIZE  1024 * 3
#define OTW_TASK_PRIORITY    (osPriority_t) osPriorityLow
#define OTW_TASK_NAME        "CanOtwTask"
#define OTW_TASK_DELAY_MS    10
#define OTW_MSG_TIMEOUT       0

#define OTW_WAIT_TIME_MS     5000


#define OTW_CAN_DATA_INIT      {     \
  .can_id = CAN_1,                   \
  .msg_id = OTW_REQUEST_ID,          \
  .msg_len = 8,                      \
  .msg_data = {0},                   \
  .datetime = 0,                     \
  .epoch_time = 0,                   \
}

#define OTW_DATA_INIT      {        \
  .can_data = OTW_CAN_DATA_INIT,    \
  .otw_status = OTW_NO_OPERATIONS,  \
}

typedef enum 
{ 
  OTW_NO_OPERATIONS = 0,
  OTW_REQUEST_ALLOW,
  OTW_RESPONCE_ALLOW,

} otw_status_t;

typedef struct 
{
  can_data_t    can_data;
  otw_status_t  otw_status;

} otw_data_t;

void canOTWTaskHndlr(void *argument);
RV_t OTW_init(void);
RV_t otw_set_request_data(can_data_t can_data);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_COMM_OTW_H__ */
