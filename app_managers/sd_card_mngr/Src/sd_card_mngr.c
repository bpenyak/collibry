#include "sd_card_mngr.h"
#include <string.h>
#include "sdmmc.h"

#define SD_CARD_MODULE     "SD_CRD"

static void sd_card_task(void *arg);
static RV_t sd_card_check_reason_to_storing_data(void);
static RV_t sd_card_storing_data_handler(void);
static RV_t sd_card_data_store(sd_card_data_storing_operation_t operation);
static RV_t sd_card_create_data_string(uint8_t *str_data, data_record_t data_record);
static void sd_card_get_log_file_path(uint8_t *path);

// Definitions for SD_card data record queue
static osMessageQueueId_t sd_card_data_record_queue_handle;
const osMessageQueueAttr_t sd_card_data_record_queue_handle_attributes = {
    .name = "sd_card_data_record_queue"
};

// Definitions for SD card task
osThreadId_t sd_card_task_handle;
/* Definitions for Task */
const osThreadAttr_t sd_card_task_attributes = {
    .name = "sd_card_task",
    .stack_size = SD_CARD_TASK_SIZE,
    .priority = osPriorityNormal,
};

osMessageQueueId_t get_sd_card_data_record_queue_hndlr(void)
{
    return sd_card_data_record_queue_handle;
}

static RV_t sd_card_create_data_string(uint8_t *str_data, data_record_t data_record)
{
  RV_t status = RV_FAILURE;

  switch (data_record.record_type)
  {
  case DATA_REC_RD_TYPE_CAN:
    snprintf(str_data, DRS_TEMP_DUMP_BUFFER_SIZE, "d%X.c%X[%X]=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,td= %d;\r\n", (unsigned int)data_record.payload.can.slot_id,
                                                                                                                  (unsigned int)data_record.payload.can.can_id,
                                                                                                                  (unsigned int)data_record.payload.can.msg_id,
                                                                                                                  (unsigned int)data_record.payload.can.data[0],
                                                                                                                  (unsigned int)data_record.payload.can.data[1],
                                                                                                                  (unsigned int)data_record.payload.can.data[2],
                                                                                                                  (unsigned int)data_record.payload.can.data[3],
                                                                                                                  (unsigned int)data_record.payload.can.data[4],
                                                                                                                  (unsigned int)data_record.payload.can.data[5],
                                                                                                                  (unsigned int)data_record.payload.can.data[6],
                                                                                                                  (unsigned int)data_record.payload.can.data[7],
                                                                                                                  (unsigned int)data_record.timestamp);   
    status = RV_SUCCESS;                                                                                                                                                                                                            
    break;
  case DATA_REC_RD_TYPE_GPS:
    snprintf(str_data, DRS_TEMP_DUMP_BUFFER_SIZE, "gps=%.7f,%.7f,%.1f,%.1f,%.1f,td=%d;\r\n",data_record.payload.gps.latitude,
                                                                                            data_record.payload.gps.longtitude,
                                                                                            data_record.payload.gps.altitude,
                                                                                            data_record.payload.gps.speed,
                                                                                            data_record.payload.gps.course,
                                                                                            data_record.timestamp);  
    status = RV_SUCCESS;                                                                                     
    break;
  case DATA_REC_RD_TYPE_GPIO:
    /* code */
    status = RV_SUCCESS; 
    break;    
  case DATA_REC_RD_TYPE_ADC:
    /* code */
    status = RV_SUCCESS; 
    break; 
  default: 
    break;
  }

  counter ++;
  return status;
}

static RV_t sd_card_check_reason_to_storing_data(void)
{
  RV_t status = RV_FAILURE;
  uint32_t message_count = 0;
  static bool start_storing = false;

  message_count = osMessageQueueGetCount(get_sd_card_data_record_queue_hndlr());
  if((!start_storing) && (message_count > SD_CARD_MAX_MSG_LEN_TO_STORING)) 
  {
    start_storing = true;
  }

  if (start_storing && (message_count > SD_CARD_MIN_MSG_LEN_TO_STORING))
  {
    status = RV_SUCCESS;
  }
  else if (start_storing && (message_count <= SD_CARD_MIN_MSG_LEN_TO_STORING))
  {
    start_storing = false;
  }

  return status;
}

static RV_t get_msg_from_sd_card_queue(data_record_t *msg_ptr)
{
    assert_param(msg_ptr);

    RV_t status = osMessageQueueGet(sd_card_data_record_queue_handle, msg_ptr, 0, 0);
    
    return status;
}

static void sd_card_get_log_file_path(uint8_t *path)
{
  uint8_t log_file_name[13] = "tests.txt";
  log_file_name[9] = '\0';
  memcpy(path, log_file_name, strlen(log_file_name));  
}

static RV_t sd_card_data_store(sd_card_data_storing_operation_t operation)
{
  RV_t status = RV_FAILURE;

  data_record_t data_record = {0};
  static bool is_mount_fs = false;
  static bool is_file_open = false;

  static FATFS file_system;
  static FIL file;
  UINT bytes_written;
  FRESULT res;

  uint8_t path[SD_CARD_FILE_NAME_MAX_LENGHT] = {'\0'};
  uint8_t str_buf[SD_CARD_STRING_DATA_SIZE] = {0};
  

  switch (operation)
  {
  case SD_CARD_STORING_START:
    //mount file system once
    if (!is_mount_fs)
    {
      if (FR_OK == f_mount(&file_system, "", 1))
      {
        is_mount_fs = true;
      }
      else
      {
        // try to remount sd card 
        is_file_open = false;
        is_mount_fs = false;

        MX_FATFS_UnInit();
        HAL_SD_DeInit(&hsd1);     
        f_mount(NULL, "", 1);  
        HAL_Delay(10);   
        MX_FATFS_Init();
        HAL_Delay(10);
        if (FR_OK == f_mount(&file_system, "", 1))
        {
          is_mount_fs = true;
        }
      }
    }

    // if file system mounted is OK, try to open file
    if (is_mount_fs && (!is_file_open))
    {
      sd_card_get_log_file_path(path);

      if (FR_OK == f_open(&file, (char*)path, FA_OPEN_APPEND | FA_WRITE))
      {
        // If file is existing. Open tu write append
        is_file_open = true;
      }
      else if (FR_OK == f_open(&file, (char*)path, FA_CREATE_NEW | FA_WRITE))
      {
        // If file not exist. Created file and open
        is_file_open = true;
      }
      else
      {
        // File not possibility created
        is_file_open = false;
      }
    }   

    // Try to write data to file
    if (is_mount_fs && is_file_open)
    {
      status = get_msg_from_sd_card_queue(&data_record);    
      if (RV_SUCCESS == status) 
      {
        // If getting message from queue is success. Creating data string
        status = sd_card_create_data_string(str_buf, data_record);
      }

      if (RV_SUCCESS == status) 
      {
        // If created data string is success. Try to append data to log file
        if (FR_OK != f_lseek(&file, f_size(&file)))
        {
          status = RV_FAILURE;
        }
        
        if (FR_OK != f_write(&file, str_buf, strlen(str_buf), &bytes_written))
        {
          status = RV_FAILURE;
        }
        
        if (FR_OK != f_sync(&file))
        {
          status = RV_FAILURE;
        }
      }
    }

    break;

  case SD_CARD_STORING_STOP:
    // unmount filesystem if is was mounted 
    status = RV_SUCCESS;
    if (is_mount_fs)
    {
      if (FR_OK == f_close(&file))
      {
        is_file_open = false;
      }
      else
      {
        status = RV_FAILURE;
      }

      if (FR_OK == f_mount(NULL, "", 1))
      {
        is_mount_fs = false;
      }
      else
      {
        status = RV_FAILURE;
      }
    }
    break;

  default:
    break;
  }

}

static RV_t sd_card_storing_data_handler(void)
{
  RV_t status = RV_FAILURE;

  if (RV_SUCCESS == sd_card_check_reason_to_storing_data())
  {
    status = sd_card_data_store(SD_CARD_STORING_START);
  }
  else
  {
    status = sd_card_data_store(SD_CARD_STORING_STOP);
    // TODO: add storing_internall status, CLI command storing
  }
  return status;
}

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

    sd_card_data_record_queue_handle = osMessageQueueNew(SD_CARD_DATA_QUEUE_LENGHT, sizeof(data_record_t), &sd_card_data_record_queue_handle_attributes);
    if (NULL == sd_card_data_record_queue_handle)
    {
        break;
    } 

    sd_card_task_handle = osThreadNew(sd_card_task, NULL, &sd_card_task_attributes);
    if (NULL == sd_card_task_handle)
    {
        break;
    }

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


    //HAL_SD_MspDeInit(&hsd1);
    vTaskDelete(sd_card_task_handle);
    vQueueDelete(sd_card_data_record_queue_handle);

    DBG_LOG(SD_CARD_MODULE, "sd card deinited");
    status = RV_SUCCESS;

  } while (0);

 return status; 
}

RV_t sd_card_check_for_presenting(void)
{
  RV_t status = RV_FAILURE;

  if (SD_PRESENT == BSP_SD_IsDetected())
  {
    status = RV_SUCCESS;
  }
  
  return status;  
}

static void sd_card_task(void *arg)
{
  for (;;)
  {
    if (RV_SUCCESS == sd_card_check_for_presenting())
    {
      sd_card_storing_data_handler();
    }
    osDelay(SD_CARD_TASK_DELAY);
  }
}

/// test ///
void sd_test_write_file(void)
{

  // FATFS fileSystem;
  // FIL testFile;
  // uint8_t testBuffer[16] = "SD write success";
  // uint8_t AppBuffer[16] = "SD write Append!";
  // UINT testBytes;
  // FRESULT res;
  
  // res = f_mount(&fileSystem, "", 1);
  // uint8_t path[13] = "tests.txt";
  // path[12] = '\0';
  
  // res = f_open(&testFile, (char*)path, FA_OPEN_APPEND | FA_WRITE);
  // res = f_lseek(&testFile, f_size(&testFile));
  // res = f_write(&testFile, AppBuffer, 16, &testBytes);
  // res = f_close(&testFile);

  static data_record_t datarecord = {0};
  uint8_t msg_data[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};

  rtc_datetime_t datetime = {0};

  get_datetime(&datetime);
  datarecord.record_type = DATA_REC_RD_TYPE_CAN;
  datarecord.timestamp = RTC_ToEpoch(&datetime.time, &datetime.date);
  datarecord.payload.can.can_id = CAN_1;
  datarecord.payload.can.msg_id = 0x650;
  memcpy(&datarecord.payload.can.data, msg_data, sizeof(msg_data)); 
  datarecord.payload.can.slot_id = datarecord.payload.can.slot_id++;

  set_msg_to_queue(get_data_record_queue_hndlr(), &datarecord, CAN_CTRL_QUEUE_MSG_PRIOR, CAN_CTRL_QUEUE_MSG_TIMEOUT);

}
//// test end //////////
