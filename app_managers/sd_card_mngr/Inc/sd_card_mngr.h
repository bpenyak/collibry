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

#define SD_CARD_LOG_ENABLE              1

#define SD_CARD_TASK_SIZE               1024 * 10
#define SD_CARD_TASK_DELAY              5
#define SD_CARD_DATA_QUEUE_LENGHT       500
#define SD_CARD_MAX_PROCENT_QUEUE_LEN_TO_STORING  80
#define SD_CARD_MAX_MSG_LEN_TO_STORING  ((SD_CARD_DATA_QUEUE_LENGHT * SD_CARD_MAX_PROCENT_QUEUE_LEN_TO_STORING) / 100) // start storing data to sd card if capacity sd card data queue below the 80%
//#define SD_CARD_MAX_MSG_LEN_TO_STORING  5 // start storing data to sd card if capacity sd card data queue below the 80%
#define SD_CARD_MIN_MSG_LEN_TO_STORING  0
#define SD_CARD_STRING_DATA_SIZE        200
#define SD_CARD_FILE_NAME_MAX_LENGHT    20
#define SD_CARD_FILE_NAME_YEAR_BASE     "20"
#define SD_CARD_FILE_FORMAT             "txt"

#define SD_CARD_CHECK_FREE_SPACE_DELAY_MS       5000 // time in Miliseconds
#define SD_CARD_CRITICAL_FREE_SPACE_IN_PROCENT  15
#define SD_CARD_MIN_FILE_COUNT                  1
#define SD_CARD_MAX_FILE_IN_DISK                365
#define SD_CARD_FILE_NAME_SEPARATOR             '_'
#define SD_CARD_FILE_NAME_END_SEPARATOR         '.'

#define SD_CARD_YEAR_BASE                       2000 
#define SD_CARD_QUEUE_MSG_PRIOR                 0
#define SD_CARD_QUEUE_MSG_TIMEOUT               50


// #define SD_CARD_CRITICAL_FREE_SPACE_IN_PROCENT  10

typedef enum
{
    SD_CARD_STORING_START = 0,
    SD_CARD_STORING_STOP,
    SD_CARD_STORING_DATATYPE_COUNT
} sd_card_data_operation_t;

typedef struct
{
  uint8_t sd_data[SD_CARD_STRING_DATA_SIZE];
} sd_card_data_t;

typedef struct
{
  uint8_t   file_name[SD_CARD_FILE_NAME_MAX_LENGHT];
  uint8_t   day;
  uint8_t   month;
  uint16_t  year;
  uint32_t  timestamp;
} sd_card_file_table_t;

RV_t sd_card_mngr_init(void);
RV_t sd_card_mngr_deinit(void);
RV_t sd_card_check_for_presenting(void);
RV_t sd_card_data_record_handler(data_record_t data_record);
RV_t sd_card_internal_evt_handler(uint8_t *evt_msg);
RV_t sd_card_cli_command_handler(int status, int argc, char ** argv);
void sd_card_prepare_to_reboot(bool state);

osMessageQueueId_t get_sd_card_data_record_queue_hndlr(void);

void sd_test_write_file(void);

#ifdef __cplusplus
}
#endif

#endif
