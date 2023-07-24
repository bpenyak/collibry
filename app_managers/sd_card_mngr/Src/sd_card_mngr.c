#include "sd_card_mngr.h"

#define SD_CARD_MODULE     "SD_CRD"

RV_t sd_card_mngr_init(void)
{
  RV_t status = RV_FAILURE;
  static bool is_init = false;
  do
  {
    if (is_init)
    {
      break;
    }
    is_init = true;

    MX_SDMMC1_SD_Init();
    DBG_LOG(SD_CARD_MODULE, "sd card inited");

    MX_FATFS_Init();
    DBG_LOG(SD_CARD_MODULE, "FAT FS inited");
    status = RV_SUCCESS;

  } while (0);

 return status; 
}

RV_t sd_card_mngr_deinit(void)
{
  RV_t status = RV_FAILURE;
  static bool is_deinit = false;
  do
  {
    if (is_deinit)
    {
      break;
    }
    is_deinit = true;

    HAL_SD_MspDeInit();
    DBG_LOG(SD_CARD_MODULE, "sd card deinited");
    status = RV_SUCCESS;

  } while (0);

 return status; 
}


void sd_test_write_file(void)
{

  FATFS fileSystem;
  FIL testFile;
  uint8_t testBuffer[16] = "SD write success";
  uint8_t AppBuffer[16] = "SD write Append!";
  UINT testBytes;
  FRESULT res;
  
  res = f_mount(&fileSystem, "", 1);
  uint8_t path[13] = "tests.txt";
  path[12] = '\0';
  
  res = f_open(&testFile, (char*)path, FA_OPEN_APPEND | FA_WRITE);
  res = f_lseek(&testFile, f_size(&testFile));
  res = f_write(&testFile, AppBuffer, 16, &testBytes);
  res = f_close(&testFile);

}
