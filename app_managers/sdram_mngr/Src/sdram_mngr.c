#include "sdram_mngr.h"

RV_t sdram_mngr_deinit(void)
{
  RV_t status = RV_FAILURE;
  bool is_deinit = false;

  do
  {
    if (is_deinit)
    {
      DBG_LOG("","Deinit SDRAM break");
      break;
    }

    if (SDRAM_OK == BSP_SDRAM_DeInit())
    {
      status = RV_SUCCESS;
      is_deinit = true;
      DBG_LOG("","Deinit SDRAM ");
    }
    else 
    {
      DBG_LOG("","Deinit SDRAM wrong");
    }
  } while (0);

  return status;
}

RV_t sdram_mngr_init(void)
{
  RV_t status = RV_FAILURE;
  bool is_init = false;

  do
  {
    if (is_init)
    {
      DBG_LOG("","Init SDRAM break");
      break;
    }

    if (SDRAM_OK == BSP_SDRAM_Init())
    {
      status = RV_SUCCESS;
      is_init = true;
      DBG_LOG("","Init SDRAM ");
    }
    else 
    {
      DBG_LOG("","Init SDRAM wrong");
    }
  } while (0);

  return status;
}

RV_t sdram_mngr_read_data_32(uint32_t uwStartAddress, uint32_t *pData, uint32_t uwDataSize)
{
  RV_t status = RV_FAILURE;
  uint8_t read_status = SDRAM_ERROR;
  //read for 32 bytes pieces from sdram
  read_status = BSP_SDRAM_ReadData( uwStartAddress, pData, uwDataSize);
  if (SDRAM_OK == read_status)
  {
    status = RV_SUCCESS;
  }
  
  return status;
}

RV_t sdram_mngr_write_data_32(uint32_t uwStartAddress, uint32_t *pData, uint32_t uwDataSize)
{
  RV_t status = RV_FAILURE;
  uint8_t write_status = SDRAM_ERROR;
  //write for 32 bytes pieces to sdram
  write_status = BSP_SDRAM_WriteData( uwStartAddress, pData, uwDataSize);
  if (SDRAM_OK == write_status)
  {
    status = RV_SUCCESS;
  }
  
  return status;
}

RV_t sdram_mngr_read_data_32_dma(uint32_t uwStartAddress, uint32_t *pData, uint32_t uwDataSize)
{
  RV_t status = RV_FAILURE;
  uint8_t read_status = SDRAM_ERROR;
  //read for 32 bytes pieces from sdram
  read_status = BSP_SDRAM_ReadData_DMA( uwStartAddress, pData, uwDataSize);
  if (SDRAM_OK == read_status)
  {
    status = RV_SUCCESS;
  }
  
  return status;
}

RV_t sdram_mngr_write_data_32_dma(uint32_t uwStartAddress, uint32_t *pData, uint32_t uwDataSize)
{
  RV_t status = RV_FAILURE;
  uint8_t write_status = SDRAM_ERROR;
  //write for 32 bytes pieces to sdram
  write_status = BSP_SDRAM_WriteData_DMA( uwStartAddress, pData, uwDataSize);
  if (SDRAM_OK == write_status)
  {
    status = RV_SUCCESS;
  }
  
  return status;
}