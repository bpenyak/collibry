#ifndef __SD_CARD_MNGR__
#define __SD_CARD_MNGR__
#ifdef __cplusplus
 extern "C" {
#endif

#include "cmsis_os.h"
#include "queue.h"
#include "main.h"
#include "qspi.h"
#include <stdbool.h>
#include "common_types.h"
#include "logs.h"
#include "sdmmc.h"
#include "fatfs.h"
#include "drs.h"
#include "rtc.h"

#define SD_CARD_TASK_SIZE   1024 * 10
#define SD_CARD_TASK_DELAY  50

RV_t sd_card_mngr_init(void);
RV_t sd_card_mngr_deinit(void);

void sd_test_write_file(void);

#ifdef __cplusplus
}
#endif

#endif
