#include <stdarg.h>
#include <string.h>
#include <stdint.h>
#include "cli_mngr.h"
#include "microrl.h"
#include "cli_cmd.h"
#include "flash_common.h"
#include "stream_buffer.h" 
#include "sd_card_mngr.h"
#include "aws_mqtt_mngr.h"
#include "wdg_mngr.h"

#define CLI_MODULE      "CLIM"

#define SERIAL_UART	huart3

static uint8_t recv = 0;
uint8_t tx_data[CLI_BUFF_SIZE] = {0};
static uint8_t cert_data[CLI_BUFF_SIZE] = {0};
static cli_mngr_mode_t cli_mode = CLI_NORMAL_MODE;
static uint32_t t_exit_from_normal_md = 0;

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
#define CLI_STR_LENGTH      (1024 * 2)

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
/*                          PRIVATE FUNCTIONS                                 */ 
/******************************************************************************/
static uint32_t get_exit_from_norlal_md_time(void)
{
  return t_exit_from_normal_md;
}

static cli_mngr_mode_t cli_get_mode(void)
{
  return cli_mode;
}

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

static void return_in_nomal_mode_for_timeout()
{
  uint32_t timestamp = 0;

  timestamp = pdTICKS_TO_MS(xTaskGetTickCount());

  if ((get_exit_from_norlal_md_time() + CLI_RETURN_TO_NORMAL_MODE_DELAY_MS) < timestamp)
  {
    cli_printf("Return to normal mode for timeout \r\n>");
    cli_set_mode(CLI_NORMAL_MODE);
  }
}

static RV_t sertificate_store_hndlr(cli_mngr_mode_t cert_type, uint8_t *cert_data)
{
  RV_t status = RV_FAILURE;
  qspi_data_t data = {0};

  data.len = CLI_BUFF_SIZE;
  data.data = cert_data;

  switch (cert_type)
  {
  case CLI_UCC_MODE:
      data.address = FLASH_ADDR_CLIENT_CERT;
    break;

  case CLI_URC_MODE:
      data.address = FLASH_ADDR_ROOT_CERT;
    break;

  case CLI_UPK_MODE:
      data.address = FLASH_ADDR_PRIVATE_KEY;
    break;
  
  default:
    break;
  }
  
  status = qspi_mngr_set_data(&data);

  return status;
}

static void cli_upload_hndlr(uint8_t rx_data)
{
  static uint16_t data_counter = 0;
  static bool is_first_enter = false;
  static bool first_prog_bar = false;

  do
  {
    if ((rx_data == '\n') && (!is_first_enter))
    {
      memset(cert_data, 0, CLI_BUFF_SIZE);
      data_counter = 0;
      is_first_enter = true;
      cli_printf("\r\n");
      break;
    }

    cert_data[data_counter] = rx_data;       
    set_exit_from_normal_md_time(pdTICKS_TO_MS(xTaskGetTickCount()));

    if (RV_SUCCESS == cli_cert_validator(cert_data))
    {
      cli_printf("\r\n");
      osDelay(10);
      
      if (RV_SUCCESS == sertificate_store_hndlr(cli_get_mode(), cert_data))
      {
        memset(avs_get_sdram_sert_pntr(cli_get_mode()), 0, CLI_BUFF_SIZE);
        memcpy(avs_get_sdram_sert_pntr(cli_get_mode()), cert_data, CLI_BUFF_SIZE);
        cli_printf("Upload data successful \r\n");
      }
      else
      {
        cli_printf("Upload data fail \r\n");
      }
      
      #ifdef CLI_VIEW_CERT_AFTER_UPLOAD
        for (size_t i = 0; i <= data_counter; i++)
        {
          cli_printf("%c", cert_data[i]);
          set_exit_from_normal_md_time(pdTICKS_TO_MS(xTaskGetTickCount()));
        }
      #endif

      is_first_enter = false;
      cli_set_mode(CLI_NORMAL_MODE);
      cli_printf("\r\n>");
      break;
    }
    else
    {
      data_counter ++;
    }
    
  } while (0);
  
}


/******************************************************************************/ 
/*                          PUBLIC FUNCTIONS                                  */ 
/******************************************************************************/
RV_t cli_cert_validator(uint8_t *cert_data)
{
  RV_t status = RV_FAILURE;

  if (((strstr((const char*)cert_data, CLI_ROOT_START) != NULL)
    && (strstr((const char*)cert_data, CLI_ROOT_END) != NULL))
    || ((strstr((const char*)cert_data, CLI_PK_START) != NULL)
    && (strstr((const char*)cert_data, CLI_PK_END) != NULL)))
  {
    status = RV_SUCCESS;
  }
  return status;
}

void set_exit_from_normal_md_time(uint32_t time)
{
  t_exit_from_normal_md = time;
}

void cli_set_mode(cli_mngr_mode_t mode)
{
  cli_mode = mode;
}

void usb_cdc_write_str(const char *str)
{
  HAL_UART_Transmit_IT(&huart3, str, strlen (str));
  osDelay(20);
}

void cli_init(const cli_cmd_t *cmd, size_t count)
{
  cli_cmd = cmd;
  cmd_count = count;
  microrl_init(&rl, usb_cdc_write_str);
  microrl_set_execute_callback(&rl, cli_execute_cb);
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

void cli_uart_ll_rx_cb(UART_HandleTypeDef *huart)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  uint8_t buff[100];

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

      switch (cli_get_mode())
      {
      case CLI_NORMAL_MODE:  
          microrl_insert_char(&rl, rx_data);
        break;
      case CLI_UCC_MODE:
      case CLI_URC_MODE:
      case CLI_UPK_MODE:
          cli_upload_hndlr(rx_data);
        break;

      default:
        break;
      }
    }

    if (cli_get_mode() != CLI_NORMAL_MODE)
    {
      return_in_nomal_mode_for_timeout();
    }
    
    wdg_feed(WDG_SYS_TASK_CLI);

    osDelay(1);
  }
}
