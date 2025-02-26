#include <string.h>
#include <stdlib.h>
#include "sd_card_mngr.h"
#include "sdmmc.h"
#include "sys_evt_mngr.h"
#include "device_cfg.h"
#include "wdg_mngr.h"

#define SD_CARD_MODULE     "SDCD"

static void sd_card_task(void *arg);
static RV_t sd_card_check_reason_to_storing_data(sd_card_data_t *msg_ptr);
static RV_t sd_card_storing_data_handler(void);
static RV_t sd_card_data_store(sd_card_data_operation_t operation, sd_card_data_t *msg_ptr);
static RV_t sd_card_get_log_file_path(uint8_t *path);
static uint16_t sd_card_get_free_spase_mb(void);
static uint8_t sd_card_get_free_spase_proc(void);
static void sd_card_free_space_checker(void);
static RV_t sd_card_delete_old_file(void);
static RV_t sd_card_fill_file_name_table(uint16_t count, uint8_t *filename);
static void sd_card_get_oldest_file_by_name(uint16_t file_counter, uint8_t *filename);
static RV_t get_msg_from_sd_card_queue(sd_card_data_t *msg_ptr);
static bool get_prepare_to_reboot_status(void);

static sd_card_file_table_t file_table[SD_CARD_MAX_FILE_IN_DISK] = {0};
static bool reboot_status = false;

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
  .priority = osPriorityIdle,
};

osMessageQueueId_t get_sd_card_data_record_queue_hndlr(void)
{
    return sd_card_data_record_queue_handle;
}

RV_t sd_card_cli_command_handler(int result, int argc, char ** argv)
{
  RV_t status = RV_FAILURE;
  sd_card_data_t str_data = {0};

  rtc_datetime_t datetime;
  get_datetime(&datetime);  
  
  do
  {
    if(!date_time_validator(&datetime))
    {
      break;
    }

    snprintf(str_data.sd_data, DRS_TEMP_DUMP_BUFFER_SIZE, "T=%d:%d:%d_%d_%d_%d CMD=",  (unsigned int)datetime.time.Hours,
                                                                                        (unsigned int)datetime.time.Minutes,
                                                                                        (unsigned int)datetime.time.Seconds,
                                                                                        (unsigned int)datetime.date.Date,
                                                                                        (unsigned int)datetime.date.Month,
                                                                                        (unsigned int)datetime.date.Year + SD_CARD_YEAR_BASE);
    
    for (size_t i = 0; i < argc; i++)
    {
      strcat(str_data.sd_data, argv[i]);
      strcat(str_data.sd_data, " ");
    }
    
    switch (result)
    {
      case -1:
        strcat(str_data.sd_data, "ERR;\r\n");
        break;

      case 0:
        strcat(str_data.sd_data, "OK;\r\n");
        break;

      default:
        break;
    }
    
    status = set_msg_to_queue(get_sd_card_data_record_queue_hndlr(), &str_data, SD_CARD_QUEUE_MSG_PRIOR, SD_CARD_QUEUE_MSG_TIMEOUT);

  } while (0);

  return status;
}

RV_t sd_card_data_record_handler(data_record_t data_record)
{
  RV_t status = RV_FAILURE;
  RTC_TimeTypeDef time = {0}; 
  RTC_DateTypeDef date = {0};
  sd_card_data_t str_data = {0};
  
  do
  {
    if (get_prepare_to_reboot_status())
    {
      break;
    }

    if (RV_SUCCESS == sd_card_check_for_presenting())
    {
      switch (data_record.record_type)
      {
        case DATA_REC_RD_TYPE_CAN:
        {
          RTC_FromEpoch((unsigned int)data_record.timestamp, &time, &date);
          snprintf(str_data.sd_data, SD_CARD_STRING_DATA_SIZE, "DR(%X).C(%X)[%X]=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,T=%d:%d:%d_%d_%d_%d;\r\n",
                                                                                                                          data_record.payload.can.slot_id,
                                                                                                                          data_record.payload.can.can_id,
                                                                                                                          data_record.payload.can.msg_id,
                                                                                                                          data_record.payload.can.data[0],
                                                                                                                          data_record.payload.can.data[1],
                                                                                                                          data_record.payload.can.data[2],
                                                                                                                          data_record.payload.can.data[3],
                                                                                                                          data_record.payload.can.data[4],
                                                                                                                          data_record.payload.can.data[5],
                                                                                                                          data_record.payload.can.data[6],
                                                                                                                          data_record.payload.can.data[7],
                                                                                                                          (unsigned int)time.Hours,
                                                                                                                          (unsigned int)time.Minutes,
                                                                                                                          (unsigned int)time.Seconds,
                                                                                                                          (unsigned int)date.Date,
                                                                                                                          (unsigned int)date.Month,
                                                                                                                          (unsigned int)date.Year + SD_CARD_YEAR_BASE); 
          status = RV_SUCCESS;
        }                                                                                                                                                                                                        
        break;

        case DATA_REC_RD_TYPE_GPS:
        {
          RTC_FromEpoch((unsigned int)data_record.timestamp, &time, &date);
          snprintf(str_data.sd_data, SD_CARD_STRING_DATA_SIZE, "GPS=%.7f,%.7f,%.1f,%.1f,%.1f,T=%d;\r\n",
                                                                                              data_record.payload.gps.latitude,
                                                                                              data_record.payload.gps.longtitude,
                                                                                              data_record.payload.gps.altitude,
                                                                                              data_record.payload.gps.speed,
                                                                                              data_record.payload.gps.course,
                                                                                              (unsigned int)time.Hours,
                                                                                              (unsigned int)time.Minutes,
                                                                                              (unsigned int)time.Seconds,
                                                                                              (unsigned int)date.Date,
                                                                                              (unsigned int)date.Month,
                                                                                              (unsigned int)date.Year + SD_CARD_YEAR_BASE);
          status = RV_SUCCESS;
        }                                                                 
        break;

        case DATA_REC_RD_TYPE_GPIO:
        {
          uint8_t gpi_idx = gpio_mngr_get_io_idx(data_record.payload.gpio.io_pin, GPIO_PIN_WORK_AS_INPUT);
          
          RTC_FromEpoch((unsigned int)data_record.timestamp, &time, &date); 
          snprintf(str_data.sd_data, SD_CARD_STRING_DATA_SIZE, "GPI(%X)=%X,T=%d;\r\n",
                                                                            data_record.payload.gpio.io_pin,
                                                                            data_record.payload.gpio.PinState,
                                                                            (unsigned int)time.Hours,
                                                                            (unsigned int)time.Minutes,
                                                                            (unsigned int)time.Seconds,
                                                                            (unsigned int)date.Date,
                                                                            (unsigned int)date.Month,
                                                                            (unsigned int)date.Year + SD_CARD_YEAR_BASE); 
          status = RV_SUCCESS; 
        }
        break;    

        case DATA_REC_RD_TYPE_ADC:
        {
          uint8_t adc_idx = gpio_mngr_get_io_idx(data_record.payload.gpio.io_pin, GPIO_PIN_WORK_AS_ADC);

          RTC_FromEpoch((unsigned int)data_record.timestamp, &time, &date);
          snprintf(str_data.sd_data, DRS_TEMP_DUMP_BUFFER_SIZE, "ADC(%X)=%.2f,T=%d;\r\n",
                                                                              data_record.payload.gpio.io_pin,
                                                                              data_record.payload.gpio.adc_val,
                                                                              (unsigned int)time.Hours,
                                                                              (unsigned int)time.Minutes,
                                                                              (unsigned int)time.Seconds,
                                                                              (unsigned int)date.Date,
                                                                              (unsigned int)date.Month,
                                                                              (unsigned int)date.Year + SD_CARD_YEAR_BASE); 
          status = RV_SUCCESS;
        }
        break; 

        default:
        {
#if SD_CARD_LOG_ENABLE
          DBG_ERR(SD_CARD_MODULE, "Invalid data record type - %d", data_record.record_type);
#endif
        } 
        break;
      }
      
      status = set_msg_to_queue(get_sd_card_data_record_queue_hndlr(), &str_data, SD_CARD_QUEUE_MSG_PRIOR, SD_CARD_QUEUE_MSG_TIMEOUT);
    }
  } while (0);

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
#if SD_CARD_LOG_ENABLE
    DBG_LOG(SD_CARD_MODULE, "SD card inited");
#endif

    MX_FATFS_Init();
#if SD_CARD_LOG_ENABLE
    DBG_LOG(SD_CARD_MODULE, "FAT FS inited");
#endif
    status = RV_SUCCESS;

    sd_card_data_record_queue_handle = osMessageQueueNew(SD_CARD_DATA_QUEUE_LENGHT, sizeof(sd_card_data_t), &sd_card_data_record_queue_handle_attributes);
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

void sd_card_prepare_to_reboot(bool state)
{
  reboot_status = state;
}

static bool get_prepare_to_reboot_status(void)
{
  return reboot_status;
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

    MX_FATFS_UnInit();
    HAL_SD_DeInit(&hsd1);  
    vTaskDelete(sd_card_task_handle);
    vQueueDelete(sd_card_data_record_queue_handle);
#if SD_CARD_LOG_ENABLE
    DBG_LOG(SD_CARD_MODULE, "sd card deinited");
#endif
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

RV_t sd_card_internal_evt_handler(uint8_t *evt_msg)
{
  RV_t status = RV_FAILURE;
  sd_card_data_t str_data = {0};

  rtc_datetime_t datetime;
  get_datetime(&datetime);

  do
  {
    if(!date_time_validator(&datetime))
    {
      break;
    }
   
    snprintf(str_data.sd_data, DRS_TEMP_DUMP_BUFFER_SIZE, "T=%d:%d:%d_%d_%d_%d ",  (unsigned int)datetime.time.Hours,
                                                                                            (unsigned int)datetime.time.Minutes,
                                                                                            (unsigned int)datetime.time.Seconds,
                                                                                            (unsigned int)datetime.date.Date,
                                                                                            (unsigned int)datetime.date.Month,
                                                                                            (unsigned int)datetime.date.Year + SD_CARD_YEAR_BASE);
    strcat(str_data.sd_data, evt_msg);
    strcat(str_data.sd_data, ";\r\n");

    status = set_msg_to_queue(get_sd_card_data_record_queue_hndlr(), &str_data, SD_CARD_QUEUE_MSG_PRIOR, SD_CARD_QUEUE_MSG_TIMEOUT);

  } while (0);

  return status;
}

static RV_t sd_card_fill_file_name_table(uint16_t count, uint8_t *filename)
{
  RV_t status = RV_FAILURE;
  uint8_t *istr;
  uint16_t counter = 0;
  uint8_t name_separator[2] = {SD_CARD_FILE_NAME_SEPARATOR, SD_CARD_FILE_NAME_END_SEPARATOR};
  uint8_t temp_name[SD_CARD_FILE_NAME_MAX_LENGHT] = {0};

  memcpy(temp_name, filename, strlen(filename));

  istr = strtok (filename, name_separator);
  if(istr != NULL)
  {
    file_table[count].day = strtol(istr, NULL, 10);
    istr = strtok (NULL, name_separator);
    if (istr != NULL)
    {
      file_table[count].month = strtol(istr, NULL, 10);
      istr = strtok (NULL, name_separator);
      if (istr != NULL)
      {
        file_table[count].year = strtol(istr, NULL, 10);
        file_table[count].timestamp = (file_table[count].year * 10000) + (file_table[count].month * 100) + file_table[count].day;
        memcpy(file_table[count].file_name, temp_name, strlen(temp_name));
        memset(temp_name, 0, strlen(temp_name));
        status = RV_SUCCESS;
      }
    }
  }

  return status;
}

static void sd_card_get_oldest_file_by_name(uint16_t file_counter, uint8_t *filename)
{
  uint16_t c = 0; 
  uint32_t min_value = 0;
  uint16_t min_index = 0;

  min_value = file_table[0].timestamp;
 
  for (c = 1; c < file_counter; c++) 
  {
    if (file_table[c].timestamp < min_value) 
    {
      min_value = file_table[c].timestamp;
      min_index = c;
    }
  }
  memcpy(filename, file_table[min_index].file_name, strlen(file_table[min_index].file_name));
}

static RV_t sd_card_delete_old_file(void)
{
  RV_t status = RV_FAILURE;
  DIR dir;                    // Directory
  FILINFO fno;                // File Info
  FRESULT  res;
  FATFS file_system;
  uint16_t file_counter = 0;
  uint8_t deleting_file_name[_MAX_LFN + 1] = {0};

  res = f_mount(&file_system, SDPath, 1);
  f_opendir(&dir, "/");       // Open Root
  res = f_findfirst(&dir, &fno, "", "*.txt"); 

  while (res == FR_OK && fno.fname[0]) 
  {         
    status = sd_card_fill_file_name_table(file_counter, fno.fname);
    if (RV_SUCCESS == status)
    {
      file_counter ++; 
    }      
    res = f_findnext(&dir, &fno);   
  }

  if (SD_CARD_MIN_FILE_COUNT < file_counter)
  {
    sd_card_get_oldest_file_by_name(file_counter, deleting_file_name);
    res = f_unlink(deleting_file_name);
#if SD_CARD_LOG_ENABLE
    DBG_LOG(SD_CARD_MODULE,"Oldest file %s is deleted \n", deleting_file_name);
#endif
  }

  f_closedir(&dir);
  res = f_mount(NULL, SDPath, 1);
  return status;
}

static void sd_card_free_space_checker(void)
{
  RV_t status = RV_FAILURE;
  uint8_t free_space_in_proc = 100;
  uint16_t free_space_in_mb = 0;

  free_space_in_mb = sd_card_get_free_spase_mb();
  free_space_in_proc = sd_card_get_free_spase_proc();
  if (free_space_in_proc <= SD_CARD_CRITICAL_FREE_SPACE_IN_PROCENT)
  {
    sd_card_delete_old_file();
  }
}

static uint16_t sd_card_get_free_spase_mb(void)
{

  static DWORD fre_sect;
  static DWORD tot_sect;
  DWORD fre_clust;
  FRESULT  res;
  FATFS file_system;
  uint16_t free_space = 0;

  static uint32_t sys_time = 0;

  if ((sys_time + SD_CARD_CHECK_FREE_SPACE_DELAY_MS) < xTaskGetTickCount())
  {
    sys_time = xTaskGetTickCount();

    res = f_mount(&file_system, SDPath, 1);
    // Warning caused by incompatible type of file_system parameter
    // Do not change as it can provoke a hard fault!
    res = f_getfree(SDPath, &fre_clust, &file_system);
    res = f_mount(NULL, SDPath, 1);

    tot_sect = (file_system.n_fatent - 2) * file_system.csize;
    fre_sect = fre_clust * file_system.csize;

    // Print the free space (assuming 512 bytes/sector)
    free_space = (uint16_t)(fre_sect / 2) / 1024;
#if SD_CARD_LOG_ENABLE
    DBG_LOG(SD_CARD_MODULE, "SD card total size: %d KiB, free size %d KiB",tot_sect / 2, fre_sect / 2);
    DBG_LOG(SD_CARD_MODULE, "SD card total size: %d MB, free size %d MB",(tot_sect / 2) / 1024, (fre_sect / 2) / 1024);
#endif
  }

  return free_space;
}

static uint8_t sd_card_get_free_spase_proc(void)
{
  static DWORD fre_sect;
  static DWORD tot_sect;
  static uint32_t sys_time = 0;

  DWORD fre_clust;
  FRESULT  res;
  FATFS file_system;
  uint8_t free_space = 100;

  if ((sys_time + SD_CARD_CHECK_FREE_SPACE_DELAY_MS) < xTaskGetTickCount())
  {
    sys_time = xTaskGetTickCount();

    res = f_mount(&file_system, SDPath, 1);
    if (res != FR_OK)
    {
      return free_space;
    }
    
    // Warning caused by incompatible type of file_system parameter
    // Do not change as it can provoke a hard fault!
    res = f_getfree(SDPath, &fre_clust, &file_system);
    if (res != FR_OK)
    {
      return free_space;
    }

    res= f_mount(NULL, SDPath, 1);
    if (res != FR_OK)
    {
      return free_space;
    }

    tot_sect = (file_system.n_fatent - 2) * file_system.csize;
    fre_sect = fre_clust * file_system.csize;

    /* Print the free space (assuming 512 bytes/sector) */
    free_space = (uint8_t)(((float)(fre_sect / 2) / 1024) / ((float)(tot_sect / 2) / 1024) * 100);
    
#if SD_CARD_LOG_ENABLE
    DBG_LOG(SD_CARD_MODULE, "SD card free space - %d%%", free_space);
#endif
  }

  return free_space;
}

static RV_t sd_card_check_reason_to_storing_data(sd_card_data_t *msg_ptr)
{
  RV_t status = RV_FAILURE;
  uint32_t message_count = 0;
  static bool start_storing = false;

  message_count = osMessageQueueGetCount(get_sd_card_data_record_queue_hndlr());
  if((!start_storing) && (message_count > SD_CARD_MAX_MSG_LEN_TO_STORING)) 
  {
#if SD_CARD_LOG_ENABLE
    DBG_LOG(SD_CARD_MODULE, "START log write");
#endif
    start_storing = true;
  }

  if (start_storing && (message_count > SD_CARD_MIN_MSG_LEN_TO_STORING))
  {
    status = RV_SUCCESS;
    status = get_msg_from_sd_card_queue(msg_ptr); 
  }
  else if (start_storing && (message_count <= SD_CARD_MIN_MSG_LEN_TO_STORING))
  {
    start_storing = false;
  }
  // prepare to reboot
  if (get_prepare_to_reboot_status() && (message_count > SD_CARD_MIN_MSG_LEN_TO_STORING))
  {
    status = RV_SUCCESS;
    status = get_msg_from_sd_card_queue(msg_ptr); 
  }

  return status;
}

static RV_t get_msg_from_sd_card_queue(sd_card_data_t *msg_ptr)
{
  assert_param(msg_ptr);

  RV_t status = osMessageQueueGet(sd_card_data_record_queue_handle, msg_ptr, 0, 0);
  
  return status;
}

static RV_t sd_card_get_log_file_path(uint8_t *path)
{
  uint8_t log_file_name[SD_CARD_FILE_NAME_MAX_LENGHT] = {0}; 
  uint8_t error_log_file_name[SD_CARD_FILE_NAME_MAX_LENGHT] = {"temp.txt"}; 

  RV_t status = RV_FAILURE;
  rtc_datetime_t datetime = {0};
  uint8_t day[5] = {0};  
  char month[5] = {0};  
  char year[5] = {0}; 

  get_datetime(&datetime);
 
  if (date_time_validator(&datetime))
  {
    itoa(datetime.date.Date, day, 10);
    itoa(datetime.date.Month, month, 10);
    itoa(datetime.date.Year, year, 10);
    sprintf(log_file_name,"%s_%s_%s%s.%s",day, month, SD_CARD_FILE_NAME_YEAR_BASE, year, SD_CARD_FILE_FORMAT);

    memcpy(path, log_file_name, strlen(log_file_name));  
    status = RV_SUCCESS;
  }
  else
  {
    memcpy(path, error_log_file_name, strlen(error_log_file_name));  
  }

  return status;  
}

static RV_t sd_card_data_store(sd_card_data_operation_t operation,  sd_card_data_t *str_buf)
{
  RV_t status = RV_FAILURE;
  static bool is_mount_fs = false;
  static bool is_file_open = false;

  static FATFS file_system;
  static FIL file;
  UINT bytes_written;
  FRESULT res;

  uint8_t path[SD_CARD_FILE_NAME_MAX_LENGHT] = {'\0'};

  switch (operation)
  {
    case SD_CARD_STORING_START:
      if (!is_mount_fs)
      {
        //get free spase in sd card
        if (FR_OK == f_mount(&file_system, SDPath, 1))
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
          f_mount(NULL, SDPath, 1);  
          HAL_Delay(10);   
          MX_FATFS_Init();
          HAL_Delay(10);
          if (FR_OK == f_mount(&file_system, SDPath, 1))
          {
            is_mount_fs = true;
          }
        }
      }
    
      // if file system mounted is OK, try to open file
      if (is_mount_fs && (!is_file_open))
      {
        sd_card_get_log_file_path(path);
        res = f_open(&file, (char*)path, FA_OPEN_APPEND | FA_WRITE);
        if (FR_OK == res)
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
          // If created data string is success. Try to append data to log file
          if (FR_OK != f_lseek(&file, f_size(&file)))
          {
            status = RV_FAILURE;
          }
          
          if (FR_OK != f_write(&file, str_buf->sd_data, strlen(str_buf->sd_data), &bytes_written))
          {
            status = RV_FAILURE;
          }
          
          if (FR_OK != f_sync(&file))
          {
            status = RV_FAILURE;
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

        if (FR_OK == f_mount(NULL, SDPath, 1))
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
  return status;
}

static RV_t sd_card_storing_data_handler(void)
{
  RV_t status = RV_FAILURE;
  static bool is_storing = false;
  sd_card_data_t str_buf = {0};
  
  if (RV_SUCCESS == sd_card_check_reason_to_storing_data(&str_buf))
  {
    is_storing = true;
    if (RV_SUCCESS == sd_card_check_for_presenting())
    {
      status = sd_card_data_store(SD_CARD_STORING_START, &str_buf);
    }
  }
  else
  {
    if (is_storing)
    {      
#if SD_CARD_LOG_ENABLE
    	DBG_LOG(SD_CARD_MODULE, "END log write");
#endif
      status = RV_SUCCESS;
      if (RV_SUCCESS == sd_card_check_for_presenting())
      {
        status = sd_card_data_store(SD_CARD_STORING_STOP, &str_buf);   
      }
      if (RV_SUCCESS == status)
      {
        is_storing = false;
        if (get_prepare_to_reboot_status())
        {
#if SD_CARD_LOG_ENABLE
          DBG_WRN(SD_CARD_MODULE, "Prepare to REBOOT");
#endif
          sys_evt_t sys_evt_data;
          sys_evt_data.system_event = SYS_REBOOT;
          sys_evt_mngr_send_to_queue(sys_evt_data);
          sd_card_prepare_to_reboot(false);
        }
      }
    }
    if (RV_SUCCESS == sd_card_check_for_presenting())
    {
      sd_card_free_space_checker();
    }
  }
  return status;
}

static void sd_card_task(void *arg)
{
  for (;;)
  {
    sd_card_storing_data_handler();

    wdg_feed(WDG_SYS_TASK_SD_CARD);

    osDelay(SD_CARD_TASK_DELAY);
  }
}
