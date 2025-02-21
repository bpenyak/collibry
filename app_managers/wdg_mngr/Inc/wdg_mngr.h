/**
 * @file        wdg_mngr.h
 * @brief       System watchdog API
 *
 * @copyright   Copyright (c) 2025 Lemberg Solutions. All Rights Reserved.
 * @author      Ruslan Diachenko ruslan.diachenko@lembergsolutions.com
 */

 #ifndef __WDG_MNGR__
 #define __WDG_MNGR__
 #ifdef __cplusplus
 extern "C" {
 #endif
 
 /* Included Files */
 
 #include "common_types.h"
 
 /* Public Types */
 
 /**
  * @brief System tasks tracked by watchdog enumeration.
  */
 typedef enum {
     WDG_SYS_TASK_DEFAULT = 0,
     WDG_SYS_TASK_AWS_DATA,
     WDG_SYS_TASK_AWS_OTA,
     WDG_SYS_TASK_CAN_TX,
     WDG_SYS_TASK_CAN_RX,
     WDG_SYS_TASK_CLI,
     WDG_SYS_TASK_DRS,
     WDG_SYS_TASK_GPIO,
     WDG_SYS_TASK_LTE_GPS,
     WDG_SYS_TASK_LWIP,
     WDG_SYS_TASK_NETWORK,
     WDG_SYS_TASK_QSPI,
     WDG_SYS_TASK_SD_CARD,
     WDG_SYS_TASK_SYS_EVT,
     WDG_SYS_TASK_MAX,
 } wdg_sys_task_t;
 
 /* Public Function Prototypes */
 
 /**
  * @brief Initialize watchdog manager.
  */
 void wdg_init(void);
 
 /**
  * @brief Feed watchdog with given task.
  * 
  * @param task System task.
  */
 void wdg_feed(wdg_sys_task_t task);
 
 #ifdef __cplusplus
 }
 #endif
 
 #endif /* __WDG_MNGR__ */