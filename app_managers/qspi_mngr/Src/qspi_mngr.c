#include "qspi_mngr.h"


RV_t qspi_mngr_init(void)
{
  RV_t status = RV_FAILURE;
  bool is_init = false;

  do
  {
    if (is_init)
    {
      break;
    }

    is_init = true;

    if (QSPI_OK == QSPI_Init())
    {
      status = RV_SUCCESS;
    }
     
  } while (0);
  
  return status;  
}

RV_t qspi_mngr_deinit(void)
{
  RV_t status = RV_FAILURE;
  bool is_deinit = false;

  do
  {
    if (is_deinit)
    {
      break;
    }

    is_deinit = true;

    if (QSPI_OK == QSPI_DeInit())
    {
      status = RV_SUCCESS;
    }
     
  } while (0);
  
  return status;  
}

void test(void)
{
  uint32_t address = 0;
  char * writeData = "123456Hello world!";
  char data[50] = {};
  size_t size = strlen(writeData);
  
  
  // Erase sector
  QSPI_Erase_Block(address);
  
  // Write data
  QSPI_Write((uint8_t*)writeData, address, size);
  
  // Read data
  QSPI_Read((uint8_t*)data, address, size);
  
  printf("Read %s from QSPI\r\n", data); // prints: "Hello world!" instead of "123456Hello world!"

}