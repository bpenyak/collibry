#ifndef __SYS_EVT_MNGR__
#define __SYS_EVT_MNGR__
#ifdef __cplusplus
 extern "C" {
#endif

#include "cmsis_os.h"
#include "queue.h"
#include "main.h"
#include "qspi.h"
#include <stdbool.h>
#include "common_types.h"
#include "logs.h"
#include "sdmmc.h"
#include "fatfs.h"
#include "drs.h"
#include "rtc.h"

#define SYS_EVT_LOG_ENABLE              1
#define SYS_EVT_TASK_DELAY              1000
#define SYS_EVT_TASK_SIZE               1024 * 4
#define SYS_EVT_QUEUE_LENGHT            10
#define SYS_EVT_QUEUE_MSG_TIMEOUT       0
#define SYS_EVT_MSG_PRIOR               0
#define SYS_EVT_TX_QUEUE_MSG_TIMEOUT    50

typedef enum
{
  SYS_REBOOT,
  SYS_EVT_MAX_VAL,
} sys_evt_type_t;


typedef struct
{
  sys_evt_type_t system_event;
} sys_evt_t;

osMessageQueueId_t get_sys_evt_queue_hndlr(void);
RV_t sys_evt_mngr_init(void);
RV_t sys_evt_mngr_deinit(void);
RV_t sys_evt_mngr_send_to_queue(sys_evt_t sys_evt_data);
void pet_watchdog(void);

#ifdef __cplusplus
}
#endif

#endif
