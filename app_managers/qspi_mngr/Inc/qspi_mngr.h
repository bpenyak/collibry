/**
  ******************************************************************************
  * @file    qspi_mngr.h
  * @brief   This file contains the common defines and functions prototypes for
  *          the qspi_mngr.c driver.
  ******************************************************************************
  */


/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __QSPI_MNGR_H
#define __QSPI_MNGR_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "cmsis_os.h"
#include "queue.h"
#include "main.h"
#include "qspi.h"
#include <stdbool.h>
#include "common_types.h"
#include "logs.h"
#include "can.h"

#define QSPI_CTRL_TASK_STACK_SIZE  1024 * 8
#define QSPI_CTRL_TASK_PRIORITY    (osPriority_t) osPriorityHigh
#define QSPI_CTRL_TASK_NAME        "qspiTask"
#define QSPI_CTRL_TASK_DELAY_MS    5

#define QSPI_CTRL_QUEUE_LENGHT      100
#define QSPI_CTRL_QUEUE_MSG_PRIOR   0
#define QSPI_CTRL_QUEUE_MSG_TIMEOUT 100
#define QSPI_CTRL_SEM_WAIT          100

typedef enum 
{
  QSPI_IDLE = 0,
  QSPI_READING,
  QSPI_WRITING,
}qspi_operation_status_t;

typedef struct 
{
  uint8_t  *data;
  uint16_t address;
  uint16_t len;
}qspi_data_t;

RV_t qspi_mngr_init(void);
RV_t qspi_mngr_deinit(void);
RV_t qspi_mngr_erase_all(void);
void qspiTaskHndlr(void *argument);
osMessageQueueId_t get_qspiQueueHandler(void);

RV_t qspi_mngr_set_data(qspi_data_t *data);
RV_t qspi_mngr_get_data(uint8_t *data, uint32_t addr, uint32_t len);

void test_queue(void);

#ifdef __cplusplus
}
#endif

#endif /* __QSPI_MNGR_H */
