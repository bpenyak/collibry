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
#include "main.h"
#include "qspi.h"
#include <stdbool.h>
#include "common_types.h"

RV_t qspi_mngr_init(void);
RV_t qspi_mngr_deinit(void);

void test(void);

#ifdef __cplusplus
}
#endif

#endif /* __QSPI_MNGR_H */
