#include <stdarg.h>
#include <string.h>
#include "cli_mngr.h"
#include "microrl.h"
#include "cli_cmd.h"

#include "stream_buffer.h" 
#include "sd_card_mngr.h"

#define CLI_MODULE      "CLIM"

static uint8_t recv = 0;
uint8_t tx_data[CLI_BUFF_SIZE] = {0};

static bool cli_datarecord_view_perm = false;

static bool get_cli_datarecord_view_permission()
{
  return cli_datarecord_view_perm;
}

void set_cli_datarecord_view_permission(bool permission)
{
  cli_datarecord_view_perm = permission;
}

StreamBufferHandle_t stream_buffer_ex = NULL;

osThreadId_t cli_TaskHandle;
/* Definitions for Task */
const osThreadAttr_t cli_task_attributes = {
  .name = CLI_TASK_NAME,
  .stack_size = CLI_TASK_STACK_SIZE,
  .priority = CLI_TASK_PRIORITY,
};

/******************************************************************************/ 
/*                              DEFINES                                       */ 
/******************************************************************************/
#define CLI_STR_LENGTH      (1024)

/******************************************************************************/ 
/*                              VARIABLES                                     */ 
/******************************************************************************/
static microrl_t rl = {0};
static const cli_cmd_t *cli_cmd = NULL;
static size_t cmd_count = 0;
/******************************************************************************/ 
/*                          FUNCTION PROTOTYPES                               */ 
/******************************************************************************/
static int cli_execute_cb(int argc, char ** argv);
static const cli_cmd_t * cli_find_by_name(const char *name);

/******************************************************************************/ 
/*                          PUBLIC FUNCTIONS                                  */ 
/******************************************************************************/
void usb_cdc_write_str(const char *str)
{
  HAL_UART_Transmit_IT(&huart3, str, strlen(str));
  osDelay (10);
}

void cli_init(const cli_cmd_t *cmd, size_t count)
{
  cli_cmd = cmd;
  cmd_count = count;
  microrl_init (&rl, usb_cdc_write_str);
  microrl_set_execute_callback (&rl, cli_execute_cb);

}

void cli_printf(char *str, ...)
{
    char buff[CLI_STR_LENGTH] = {0};
    va_list args;
    va_start(args, str);
    vsnprintf(buff, CLI_STR_LENGTH, str, args);
    va_end(args);
    usb_cdc_write_str(buff);

}

/******************************************************************************/ 
/*                          PRIVATE FUNCTIONS                                 */ 
/******************************************************************************/
static const cli_cmd_t * cli_find_by_name(const char *name)
{
  for(size_t i = 0; i < cmd_count; i++) {
    if (0 == strcmp(cli_cmd[i].command, name)) {
      return &cli_cmd[i];
    }
  }
  return NULL;
}

static int cli_execute_cb(int argc, char ** argv)
{
  int status = 1;
  const cli_cmd_t *cmd = cli_find_by_name(argv[0]);
  
  // print help for all commands
  if (!strcmp(argv[0], "help") || !strcmp(argv[0], "?")) {
    for(size_t i = 0; i < cmd_count; i++) {
      cli_printf("CMD: %s > %s\n", cli_cmd[i].command, cli_cmd[i].help);
    }
    return 0;
  }

  if (NULL != cmd) {
    if (!strcmp(argv[1], "help") || !strcmp(argv[1], "?")) {
      cli_printf("CMD: %s > %s\n", cmd->command, cmd->help);
      status = 0;
    } else {
      status = cmd->func(argc - 1, &argv[1]); //baypass first argc
      sd_card_cli_command_handler(status, argc, argv);   
    }
  }
  return status;
}

static RV_t cli_init_stream_buffer( void )   
{
  RV_t status = RV_FAILURE;
  bool is_create = false;

  do
  {
    if (is_create)
    {
      break;
    }

    stream_buffer_ex = xStreamBufferCreate( CLI_BUFF_SIZE, 1 ); 

    if (NULL != stream_buffer_ex)
    {
      status = RV_SUCCESS;
      is_create = true;
    }

  } while (0);

  return status;
  
}

void cli_uart_ll_rx_cb(UART_HandleTypeDef *huart)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  /* Receive one byte in interrupt mode */

  xStreamBufferSendFromISR (stream_buffer_ex, (const void *)&recv, sizeof(recv), &xHigherPriorityTaskWoken);
  portEND_SWITCHING_ISR(xHigherPriorityTaskWoken); 

  HAL_UART_Receive_IT(&huart3, &recv, 1);
}

RV_t cli_mngr_init(void)
{
  RV_t status = RV_FAILURE;
  static bool is_init = false;

  do
  {
    if (is_init)
    {
      break;
    }

    status = cli_init_stream_buffer();

    if (RV_SUCCESS != status)
    {
      break;
    }
    
    cli_init(cli_cmd_get_list(), cli_cmd_get_count());

    cli_TaskHandle = osThreadNew(cli_Task, NULL, &cli_task_attributes);

    if (NULL == cli_TaskHandle)
    {
      break;
    }
    
    status = RV_SUCCESS;
    is_init = true;
    DBG_LOG(CLI_MODULE, "CLI init completed");

  } while (0);
  
  return status;
}

RV_t cli_deinit(void)
{
  RV_t status = RV_FAILURE;
  static bool is_deinit = false;

  do
  {
    if (is_deinit)
    {
      break;
    }

    status = true;
    is_deinit = true;
    DBG_LOG(CLI_MODULE, "CLI deinit completed");

  } while (0);
  
  return status;
}


void cli_Task(void *argument)
{
  uint8_t rx_data = 0;

  DBG_LOG(CLI_MODULE, "CLI task started!");
  HAL_UART_Receive_IT(&huart3, &recv, 1);

  for(;;)
  {
    if (xStreamBufferBytesAvailable(stream_buffer_ex))
    {
      xStreamBufferReceive(stream_buffer_ex, (void *)&rx_data, 1, 0);
      microrl_insert_char(&rl, rx_data);
      DBG_LOG(CLI_MODULE, "CLI Received character -> %c" , rx_data);
    }
    osDelay(1);
  }
}


RV_t cli_data_record_handler(data_record_t data_record)
{
  RV_t status = RV_FAILURE;
  RTC_TimeTypeDef time = {0}; 
  RTC_DateTypeDef date = {0};
  uint8_t str_data[DRS_TEMP_DUMP_BUFFER_SIZE] = {0};
  
do
{
  if (false == get_cli_datarecord_view_permission())
  {
    break;
  }
  
    switch (data_record.record_type)
    {
    case DATA_REC_RD_TYPE_CAN:
      RTC_FromEpoch((unsigned int)data_record.timestamp, &time, &date);
      snprintf(str_data, DRS_TEMP_DUMP_BUFFER_SIZE, "d%X.c%X[%X]=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,td= %d:%d:%d_%d_%d_%d;\r\n", (unsigned int)data_record.payload.can.slot_id,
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
                                                                                                                    (unsigned int)time.Hours,
                                                                                                                    (unsigned int)time.Minutes,
                                                                                                                    (unsigned int)time.Seconds,
                                                                                                                    (unsigned int)date.Date,
                                                                                                                    (unsigned int)date.Month,
                                                                                                                    (unsigned int)date.Year + SD_CARD_YEAR_BASE);                                                                                                                                                                                                          
      break;
    case DATA_REC_RD_TYPE_GPS:
      RTC_FromEpoch((unsigned int)data_record.timestamp, &time, &date);
      snprintf(str_data, DRS_TEMP_DUMP_BUFFER_SIZE, "gps=%.7f,%.7f,%.1f,%.1f,%.1f,td= %d:%d:%d_%d_%d_%d;\r\n",data_record.payload.gps.latitude,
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
      break;
    case DATA_REC_RD_TYPE_GPIO:
      RTC_FromEpoch((unsigned int)data_record.timestamp, &time, &date);
      snprintf(str_data, DRS_TEMP_DUMP_BUFFER_SIZE, "gpio=%d,%d,%d,%d,%d,td= %d:%d:%d_%d_%d_%d;\r\n",data_record.payload.gpio.io_pin,
                                                                                              data_record.payload.gpio.pin_type,
                                                                                              data_record.payload.gpio.PinState,
                                                                                              data_record.payload.gpio.gpio_bhwr,
                                                                                              data_record.payload.gpio.timeout,
                                                                                              (unsigned int)time.Hours,
                                                                                              (unsigned int)time.Minutes,
                                                                                              (unsigned int)time.Seconds,
                                                                                              (unsigned int)date.Date,
                                                                                              (unsigned int)date.Month,
                                                                                              (unsigned int)date.Year + SD_CARD_YEAR_BASE); 
      status = RV_SUCCESS; 
      break;    
    case DATA_REC_RD_TYPE_ADC:
      RTC_FromEpoch((unsigned int)data_record.timestamp, &time, &date);
      snprintf(str_data, DRS_TEMP_DUMP_BUFFER_SIZE, "adc=%d,%.3f,%d,%d,td= %d:%d:%d_%d_%d_%d;\r\n",data_record.payload.gpio.io_pin,
                                                                                              data_record.payload.gpio.adc_val,
                                                                                              data_record.payload.gpio.gpio_bhwr,
                                                                                              data_record.payload.gpio.timeout,
                                                                                              (unsigned int)time.Hours,
                                                                                              (unsigned int)time.Minutes,
                                                                                              (unsigned int)time.Seconds,
                                                                                              (unsigned int)date.Date,
                                                                                              (unsigned int)date.Month,
                                                                                              (unsigned int)date.Year + SD_CARD_YEAR_BASE); 
      status = RV_SUCCESS; 
      break; 
    default: 
      break;
    }
    cli_printf("GDR:%s", str_data);  

} while (0);

  return status;
}
