/*
 * flash_address_common.h
 *
 *  Created on: 12 лип. 2023 р.
 *      Author: Bohdan.Peniak
 */

#ifndef QSPI_MNGR_INC_FLASH_ADDRESS_COMMON_H_
#define QSPI_MNGR_INC_FLASH_ADDRESS_COMMON_H_

#include "n25q512a.h"

#define FLASH_NEXT_BLOCK_ADDR         N25Q512A_SUBSECTOR_SIZE
#define FLASH_SYS_SETTING_START_ADDR  0

#define FLASH_ADDR_ID                 FLASH_SYS_SETTING_START_ADDR
#define FLASH_ADDR_SIM                FLASH_ADDR_ID + FLASH_NEXT_BLOCK_ADDR
#define FLASH_ADDR_CAN_SPEED          FLASH_ADDR_SIM + FLASH_NEXT_BLOCK_ADDR
#define FLASH_ADDR_CAN_FILTER         FLASH_ADDR_CAN_SPEED + FLASH_NEXT_BLOCK_ADDR

void flash_data_init(void);

#endif /* QSPI_MNGR_INC_FLASH_ADDRESS_COMMON_H_ */
