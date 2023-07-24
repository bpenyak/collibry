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

  } while (0);

 return status; 
}