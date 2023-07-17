#include "qspi_mngr.h"
#include "string.h"
#include "semphr.h"
#include "flash_common.h"

static void qspi_queue_deinit(void);
static RV_t qspi_queue_init(void);
static void check_erase_reason(uint32_t adr);
static RV_t qspi_sem_init(void);
static bool qspi_work_permission_take(uint32_t timeout);
static void qspi_work_permission_release(void);

/* Definitions for qspiTask */
const osThreadAttr_t qspiTask_attributes = {
  .name = QSPI_CTRL_TASK_NAME,
  .stack_size = QSPI_CTRL_TASK_STACK_SIZE,
  .priority = QSPI_CTRL_TASK_PRIORITY,
};

osThreadId_t qspiTaskHandle;
SemaphoreHandle_t qspi_sem;

/* Definitions for qspi queue */
osMessageQueueId_t qspiQueueHandle;

const osMessageQueueAttr_t qspiQueue_attributes = {
  .name = "qspiQueue"
};

static RV_t qspi_sem_init(void)
{
  RV_t status = RV_FAILURE;

  qspi_sem = xSemaphoreCreateMutex();
  if( qspi_sem != NULL ) 
  {
    status = RV_SUCCESS;
  }
  return status;
}

static bool qspi_work_permission_take(uint32_t timeout)
{ 
  bool status = false;
  configASSERT(qspi_sem);
    if (xSemaphoreTake( qspi_sem, ( TickType_t ) timeout ) == pdTRUE)
    {
      status = true;
    }
    else
    {
      status = false;
    }
    
  return status;
}

static void qspi_work_permission_release(void)
{
  configASSERT(qspi_sem);
  xSemaphoreGive( qspi_sem );
}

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

static void check_erase_reason(uint32_t adr)
{
  if(!(adr % N25Q512A_SUBSECTOR_SIZE))
  {
    QSPI_Erase_Block(adr);
  }
}

osMessageQueueId_t get_qspiQueueHandler(void)
{
  return qspiQueueHandle;
}

RV_t qspi_mngr_set_data(qspi_data_t *data)
{
  RV_t status;
  status = set_msg_to_queue(get_qspiQueueHandler(), data, QSPI_CTRL_QUEUE_MSG_PRIOR, QSPI_CTRL_QUEUE_MSG_TIMEOUT);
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

    if (RV_SUCCESS != qspi_sem_init())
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

RV_t qspi_mngr_get_data(uint8_t *data, uint32_t addr, uint32_t len)
{
  RV_t status = RV_FAILURE;
  configASSERT(data);
  
  if (qspi_work_permission_take(QSPI_CTRL_SEM_WAIT))
  {
    if (QSPI_OK == QSPI_Read(data, addr, len))
    {
      status = RV_SUCCESS;
    }
    qspi_work_permission_release();
  }
  return status;  
}

void qspiTaskHndlr(void *argument)
{
  qspi_data_t tx_data = {0};
  uint8_t rx_test[256] = {0};
  uint8_t tx_test[256] = {0};

  for (;;)
  {
    RV_t status = get_msg_from_queue(get_qspiQueueHandler(), &tx_data, NULL, QSPI_CTRL_QUEUE_MSG_TIMEOUT);
    //BaseType_t status = xQueueReceive(qspiQueueHandle, &tx_data, portMAX_DELAY);
    //if (status == pdTRUE)
    if (status == RV_SUCCESS)
    {
      
      if (qspi_work_permission_take(portMAX_DELAY))
      {
        check_erase_reason(tx_data.address);

        //memcpy(tx_test, tx_data.data, 256);

        //qspi_mngr_get_data(rx_test, tx_data.address, tx_data.len);

        QSPI_Write((uint8_t*)tx_data.data, tx_data.address, tx_data.len);
        qspi_work_permission_release();
        
        /* test */
        // qspi_mngr_get_data(rx_test, tx_data.address, tx_data.len);
        /* end test */
      }
    }
    osDelay(QSPI_CTRL_TASK_DELAY_MS);
  }
}

/* testing function */
void test_queue(void)
{
  qspi_data_t data_1 = {0};
  qspi_data_t data_2 = {0};
  qspi_data_t data_3 = {0};

  uint8_t *writeData_1 = "test test addr 0";
  uint8_t *writeData_2 = "test test addr 550";
  uint8_t *writeData_3 = "test test addr 4096";

  data_1.data = writeData_1;
  data_1.address = 0;
  data_1.len = strlen(writeData_1);

  qspi_mngr_set_data(&data_1);

  data_2.data = writeData_2;
  data_2.address = 550;
  data_2.len = strlen(writeData_2);

  qspi_mngr_set_data(&data_2);

  data_3.data = writeData_3;
  data_3.address = 4096;
  data_3.len = strlen(writeData_3);

  qspi_mngr_set_data(&data_3);

}
