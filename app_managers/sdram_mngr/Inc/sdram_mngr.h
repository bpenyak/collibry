/**
  ******************************************************************************
  * @file    cli.h
  * @brief   This file contains all the function prototypes for
  *          the sdram_mngr.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SDRAM_MNGR_H__
#define __SDRAM_MNGR_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f769i_sdram.h"
#include "common_types.h"
#include "cmsis_os.h"
#include "queue.h"
#include "rtc.h"
#include <stdbool.h>
#include "drs.h"
#include "logs.h"

RV_t sdram_mngr_init(void);
RV_t sdram_mngr_deinit(void);

RV_t sdram_mngr_read_data_32(uint32_t uwStartAddress, uint32_t *pData, uint32_t uwDataSize);
RV_t sdram_mngr_write_data_32(uint32_t uwStartAddress, uint32_t *pData, uint32_t uwDataSize);
RV_t sdram_mngr_read_data_32_dma(uint32_t uwStartAddress, uint32_t *pData, uint32_t uwDataSize);
RV_t sdram_mngr_write_data_32_dma(uint32_t uwStartAddress, uint32_t *pData, uint32_t uwDataSize);

#ifdef __cplusplus
}
#endif

#endif /* __SDRAM_MNGR_H__ */
