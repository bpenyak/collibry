/*
 * flash_address_common.h
 *
 *  Created on: 12 лип. 2023 р.
 *      Author: Bohdan.Peniak
 */

#ifndef QSPI_MNGR_INC_FLASH_ADDRESS_COMMON_H_
#define QSPI_MNGR_INC_FLASH_ADDRESS_COMMON_H_

#include "n25q512a.h"

#define FLASH_ADDR_NEXT N25Q512A_SUBSECTOR_SIZE

#define FLASH_ADDR_ID 0
#define FLASH_ADDR_SIM  FLASH_ADDR_ID + FLASH_ADDR_NEXT
#define FLASH_ADDR_CAN_SPEED  FLASH_ADDR_SIM + FLASH_ADDR_NEXT

void flash_data_init(void);

#endif /* QSPI_MNGR_INC_FLASH_ADDRESS_COMMON_H_ */
