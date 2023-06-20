#include "qspi_mngr.h"
#include "string.h"

static void qspi_queue_deinit(void);
static RV_t qspi_queue_init(void);


/* Definitions for qspiTask */
const osThreadAttr_t qspiTask_attributes = {
  .name = QSPI_CTRL_TASK_NAME,
  .stack_size = QSPI_CTRL_TASK_STACK_SIZE,
  .priority = QSPI_CTRL_TASK_PRIORITY,
};

osThreadId_t qspiTaskHandle;

/* Definitions for qspi queue */
static osMessageQueueId_t qspiQueueHandle;

const osMessageQueueAttr_t qspiQueue_attributes = {
  .name = "qspiQueue"
};

static RV_t qspi_queue_init(void)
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
    qspiQueueHandle = osMessageQueueNew (QSPI_CTRL_QUEUE_LENGHT, sizeof(qspi_data_t), &qspiQueue_attributes);
  
    if (NULL == qspiQueueHandle)
    {
      status = RV_FAILURE;
    }else
    {
      status = RV_SUCCESS;
    }

  } while (0);
  
  return status;
}

static void qspi_queue_deinit(void)
{
  static bool is_deinit = false;

  do
  {
    if (is_deinit)
    {
      break;
    }
    is_deinit = true;
    vQueueDelete(qspiQueueHandle);

  } while (0);
  
}

osMessageQueueId_t get_qspiQueueHandler(void)
{
  return qspiQueueHandle;
}

RV_t qspi_mngr_set_data_to_queue(qspi_data_t data)
{
  RV_t status;
  status = set_msg_to_queue(get_qspiQueueHandler(), &data, QSPI_CTRL_QUEUE_MSG_PRIOR, QSPI_CTRL_QUEUE_MSG_TIMEOUT);
  return status;
}

RV_t qspi_mngr_init(void)
{
  RV_t status = RV_FAILURE;
  bool is_init = false;

  do
  {
    if (is_init)
    {
      break;
    }

    is_init = true;

    if (QSPI_OK != QSPI_Init())
    {
      break;
    }

    if (RV_SUCCESS != qspi_queue_init())
    {
      break;
    }
      
    qspiTaskHandle = osThreadNew(qspiTaskHndlr, NULL, &qspiTask_attributes);
   
    if (NULL == qspiTaskHndlr)
    {
      break;
    }

    status = RV_SUCCESS;
     
  } while (0);
  
  return status;  
}

RV_t qspi_mngr_deinit(void)
{
  RV_t status = RV_FAILURE;
  bool is_deinit = false;

  do
  {
    if (is_deinit)
    {
      break;
    }

    is_deinit = true;

    if (QSPI_OK == QSPI_DeInit())
    {
      status = RV_SUCCESS;
    }

    qspi_queue_deinit();
    vTaskDelete(qspiTaskHandle);

  } while (0);
  
  return status;  
}

RV_t qspi_mngr_erase_all(void)
{
  RV_t status = RV_FAILURE;

  if (QSPI_OK == QSPI_Erase_Chip())
  {
    status = RV_SUCCESS;
  }
  return status;
}

void qspiTaskHndlr(void *argument)
{
  qspi_data_t data = {0};
  qspi_data_t rx_data = {0};
  char test_rx[512] = {0x00};

  for (;;)
  {
    RV_t status = get_msg_from_queue(get_qspiQueueHandler(), &data, NULL, QSPI_CTRL_QUEUE_MSG_TIMEOUT);
    if (status == RV_SUCCESS)
    {
        switch (data.operation)
        {
        case QSPI_READ_DATA:
          /* code */
          break;

        case QSPI_WRITE_DATA:
          QSPI_Erase_Block(data.address);
          QSPI_Write((uint8_t*)data.data, data.address, data.len);
          QSPI_Read(test_rx, data.address, data.len);
        	//test();
          break;

        default:
          break;
        }
    }

    osDelay(QSPI_CTRL_TASK_DELAY_MS);
  }
}





void test(void)
{
  uint32_t address = 0;
  char * writeData = "123456Hello world!";
  char test_tx[512] = {0x00};
  char test_rx[512] = {0x00};
  char data[50] = {};
  size_t size = strlen(writeData);
  
  memcpy(test_tx, 'A', 512);
  // Erase sector
  QSPI_Erase_Block(address);
  
  // Write data
  //QSPI_Write((uint8_t*)writeData, address, size);
  QSPI_Write((uint8_t*)writeData, address, 512);

  // Read data
  QSPI_Read((uint8_t*)test_rx, address, 512);
  
  printf("Read %s from QSPI\r\n", test_rx); // prints: "Hello world!" instead of "123456Hello world!"

}

void test_queue(void)
{
  qspi_data_t data = {0};
  char * writeData = "123456Hello world!";

  data.operation = QSPI_WRITE_DATA;
  data.data = writeData;
  data.address = 0;
  data.len = strlen(writeData);

  qspi_mngr_set_data_to_queue(data);
}
