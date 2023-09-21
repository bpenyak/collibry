/**
  ******************************************************************************
  * @file    lfs_mngr.h
  * @brief   This file contains all the function prototypes for
  *          the lfs_mngr.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __LFS_MNGR_H__
#define __LFS_MNGR_H__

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
#include "logs.h"
#include "lfs.h"
#include "qspi.h"


int lfs_init(void);
lfs_t * pxGetDefaultFsCtx(void);

#ifdef __cplusplus
}
#endif

#endif /* __LFS_MNGR_H__ */
