#include "cli_mngr.h"
#include <stdarg.h>
#include "microrl.h"
#include "cli_cmd.h"

#include "stream_buffer.h" 
#include "ymodem.h"

#define CLI_MODULE      "CLIM"

#define SERIAL_UART	huart3

static uint8_t recv = 0;
uint8_t tx_data[CLI_BUFF_SIZE] = {0};
static cli_mngr_mode_t cli_mode = CLI_NORMAL_MODE;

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
static osMessageQueueId_t UartUploadQueueHandle;
const osMessageQueueAttr_t UartUploadQueue_attributes = {
  .name = "UARTQueue"
};
/******************************************************************************/ 
/*                          FUNCTION PROTOTYPES                               */ 
/******************************************************************************/
static int cli_execute_cb(int argc, char ** argv);
static const cli_cmd_t * cli_find_by_name(const char *name);

/******************************************************************************/ 
/*                          PUBLIC FUNCTIONS                                  */ 
/******************************************************************************/
osMessageQueueId_t get_UartUploadQueueHandler(void)
{
  return UartUploadQueueHandle;
}

void startFWTx(uint8_t *status) 
{
	uint8_t timeout = 100;
	/* Initialise all YMODEM vars */
	YMODEM_Init();
	/* Wait for data in queue */
  
	while (osMessageQueueGetCount(get_UartUploadQueueHandler()) == 0) 
  {
		HAL_UART_Transmit(&SERIAL_UART, "C", 1, 10);
		if (--timeout == 0) 
    {
      *status = 2;
			break;
		}
		osDelay(1000);
	}
  
  if (timeout != 0)
  {
    *status = 1;
  }
}


void cli_set_mode(cli_mngr_mode_t mode)
{
  cli_mode = mode;
}

void usb_cdc_write_str(const char *str)
{
  HAL_UART_Transmit_IT(&huart3, str, strlen (str));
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

static void ymoden_hndlr(void) 
{
	uint8_t buff[CLI_BUFF_LEN];
	uint8_t payload[5];
	uint8_t payloadLen;
	uint8_t pcOutputStr[100];
	static uint8_t fwDownloading = 0;

		/* Data in. Can be from UART */
		// osMessageQueueGet(SERIAL_CMDInHandle, &buff, 0, osWaitForever);
  while (fwDownloading == 0)
  {
    startFWTx(&fwDownloading);
  }

  if (fwDownloading == 1) 
  {
    get_msg_from_queue(get_UartUploadQueueHandler(), &buff, NULL, osWaitForever);
	
			/* ABORT if "a" sent */
			if ((strcmp(buff, "a") == 0) && (strlen(buff) <= 3))
      { 
				/* Send abort */
				YMODEM_Abort(payload, &payloadLen);
				HAL_UART_Transmit(&SERIAL_UART, payload, payloadLen, 10);
			} 
      else 
      {
				for (uint8_t i = 0; i < strlen(buff); i++) {
					YMODEM_T ret = YMODEM_ReceiveByte(buff[i], payload, &payloadLen);
					switch (ret) 
          {
						case YMODEM_OK:
							break; 
						case YMODEM_TX_PENDING:
							HAL_UART_Transmit(&SERIAL_UART, payload, payloadLen, 10);
							break;
						case YMODEM_ABORTED:
							fwDownloading = 2;
							cli_printf("Aborted\r\n");
							YMODEM_Abort(payload, &payloadLen);
							HAL_UART_Transmit(&SERIAL_UART, payload, payloadLen, 10);
							break;
						case YMODEM_WRITE_ERR:
							fwDownloading = 2;
              cli_printf("Write Error\r\n");
							break;
						case YMODEM_SIZE_ERR:
							fwDownloading = 2;
              cli_printf("File too big\r\n");
							break;
						case YMODEM_COMPLETE:
							fwDownloading = 2;
              cli_printf("Download Complete\r\n");
							break;
					}
					// If transfer stopped, dont process more data
					if (ret > YMODEM_TX_PENDING) break;
				}
			}
		}
    else
    {
      cli_printf("Exit from upload mode \r\n");
      cli_set_mode(CLI_NORMAL_MODE);
    }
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

void cli_uart_ll_rx_cb(UART_HandleTypeDef *huart)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  uint8_t buff[100];

  /* Receive one byte in interrupt mode */
  switch (cli_get_mode())
  {
  case CLI_NORMAL_MODE:
      xStreamBufferSendFromISR (stream_buffer_ex, (const void *)&recv, sizeof(recv), &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken); 
      HAL_UART_Receive_IT(&huart3, &recv, 1);
    break;

  case CLI_UCC_MODE:
      HAL_UART_Receive_IT(&huart3, &buff, 1);
      xQueueSendToFrontFromISR(get_UartUploadQueueHandler(), &buff, &xHigherPriorityTaskWoken);
      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
    break;

  default:
    break;
  }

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

    UartUploadQueueHandle = osMessageQueueNew (CLI_RX_QUEUE_LENGHT, sizeof(uint8_t) * CLI_BUFF_LEN, &UartUploadQueue_attributes);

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
      switch (cli_get_mode())
      {
      case CLI_NORMAL_MODE:
          if (xStreamBufferBytesAvailable(stream_buffer_ex))
          {
            xStreamBufferReceive(stream_buffer_ex, (void *)&rx_data, 1, 0);
            microrl_insert_char(&rl, rx_data);
            DBG_LOG(CLI_MODULE, "CLI Received character -> %c" , rx_data);
          }
        break;
      case CLI_UCC_MODE:
        ymoden_hndlr();
        break;

      case CLI_URC_MODE:

        break;  

      case CLI_UPK_MODE:

        break; 

      default:
        break;
      }

    osDelay(1);
  }
}

