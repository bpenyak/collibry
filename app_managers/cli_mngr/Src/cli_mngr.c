#include "cli_mngr.h"
#include <stdarg.h>
#include "microrl.h"
#include "cli_cmd.h"

#include "stream_buffer.h" 
#include "string.h"

static uint8_t recv = 0;
uint8_t tx_data[CLI_BUFF_SIZE] = {0};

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
  HAL_UART_Transmit_IT(&huart3, (const uint8_t*)str, strlen (str));
  osDelay (1);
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

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  /* Receive one byte in interrupt mode */

  if (huart->Instance == USART3)
    {
      xStreamBufferSendFromISR (stream_buffer_ex, (const void *)&recv, sizeof(recv), &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
    } 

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

    #ifdef CLI_DBG_LOG_ENABLE
      DBG_LOG("","cli_init");
    #endif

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

    #ifdef CLI_DBG_LOG_ENABLE
      DBG_LOG("","cli_deinit");
    #endif

  } while (0);
  
  return status;
}


void cli_Task(void *argument)
{
  
  uint8_t rx_data = 0;

  #ifdef CLI_DBG_LOG_ENABLE
    DBG_LOG("","cli_task_init");
  #endif

  HAL_UART_Receive_IT(&huart3, &recv, 1);

  for(;;)
  {
    if (xStreamBufferBytesAvailable(stream_buffer_ex))
    {
      xStreamBufferReceive(stream_buffer_ex, (void *)&rx_data, 1, 0);
      microrl_insert_char(&rl, rx_data);

      #ifdef CLI_DBG_LOG_ENABLE
        DBG_LOG("","cli_receive %c" , rx_data);
      #endif

    }
    osDelay(5);
  }
}

