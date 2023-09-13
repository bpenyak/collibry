#include <string.h>
#include "drs.h"
#include "logs.h"
#include "flash_common.h"
#include "device_cfg.h"
#include  "qspi_mngr.h"
#include "sd_card_mngr.h"
#include "data_compressor.h"
#include "cli_mngr.h"


#define DRS_TASK_DELAY                  1
#define DRS_CIRC_BUFFER_SIZE            2000
#define DRS_DUMP_BUFFER_SIZE            (4096 * 32)

#define DRS_TEST_RECORDS_TO_DUMP_COUNT  1000

#define DRS_MODULE    "DRSM"

static uint16_t device_id = TM_DEVICE_ID_DEF;
static drs_rapid_mode_t rapid_mode_data = {0};
static drs_telemetry_conf_t drs_collection_data = {0};

// Definitions for Data Record input queue
static osMessageQueueId_t data_record_queue_handle;
const osMessageQueueAttr_t data_record_queue_handle_attributes = {
    .name = "data_record_queue"
};

// Definitions for Data Record task
osThreadId_t data_record_task_handle;
/* Definitions for Task */
const osThreadAttr_t data_record_task_attributes = {
    .name = "data_record_task",
    .stack_size = 1024 * 15,
    .priority = osPriorityNormal,
};

static drs_status_t drs_status; 
__attribute__((section("sdram_block"))) static char dump_buffer[DRS_DUMP_BUFFER_SIZE] = { 0 };
__attribute__((section("sdram_block"))) static char compr_buffer[DRS_DUMP_BUFFER_SIZE] = { 0 };

static void data_record_task(void *arg);

// Circular buffer stuff...
// Since return values have a good correlation with RV_t we can use it to check statuses
// NOTE: This is a modified version of classic circular buffer with dynamic memory allocation.
// Static memory allocation is used to preventy possible memory failures.
// Buffer data type is changed to data_record_t to meet project needs.
typedef struct {
	data_record_t buffer[DRS_CIRC_BUFFER_SIZE];
	size_t head;
	size_t tail;
	bool full;
} circular_buf_t;

typedef circular_buf_t* cbuf_handle_t;

__attribute__((section("sdram_block"))) static circular_buf_t data_record_mem_buffer = { 0 };

/// Pass in a storage buffer and size
/// Returns a circular buffer handle
static cbuf_handle_t circular_buf_get_handle(void);
/// Put version 1 continues to add data if the buffer is full
/// Old data is overwritten
static void circular_buf_put(cbuf_handle_t me, data_record_t data);
/// Retrieve a value from the buffer
/// Returns 0 on success, -1 if the buffer is empty
static int circular_buf_get(cbuf_handle_t me, data_record_t * data);
/// Returns true if the buffer is empty
static bool circular_buf_empty(cbuf_handle_t me);
/// Returns the current number of elements in the buffer
static size_t circular_buf_size(cbuf_handle_t me);

// These functions are not used so covered with #if 0
#if 0
/// Put Version 2 rejects new data if the buffer is full
/// Returns 0 on success, -1 if buffer is full
static int circular_buf_put2(cbuf_handle_t me, data_record_t data);
/// Reset the circular buffer to empty, head == tail
static void circular_buf_reset(cbuf_handle_t me);
/// Returns true if the buffer is full
static bool circular_buf_full(cbuf_handle_t me);
#endif

static RV_t get_msg_from_drs_queue(data_record_t *msg_ptr)
{
    assert_param(msg_ptr);

    RV_t status = osMessageQueueGet(data_record_queue_handle, msg_ptr, 0, 0);
    
    return status;
}

osMessageQueueId_t get_data_record_queue_hndlr(void)
{
    return data_record_queue_handle;
}

RV_t drs_init(void)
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
        data_record_queue_handle = osMessageQueueNew(DRS_QUEUE_LENGHT, sizeof(data_record_t), &data_record_queue_handle_attributes);
        if (NULL == data_record_queue_handle)
        {
            break;
        } 

        data_record_task_handle = osThreadNew(data_record_task, NULL, &data_record_task_attributes);
        if (NULL == data_record_task_handle)
        {
            break;
        }

        // TODO: this stuff should be configurable
        drs_status.dump_type = DRS_DATA_DUMP_RECORD_NUM_BASED;
        drs_status.max_records = DRS_TEST_RECORDS_TO_DUMP_COUNT;

        // Set all buffers
        memset(dump_buffer, 0, sizeof(dump_buffer));
        memset(compr_buffer, 0, sizeof(compr_buffer));
        memset(&data_record_mem_buffer, 0, sizeof(data_record_mem_buffer));

        status = RV_SUCCESS;
    } while (0);

    if (RV_SUCCESS == status)
    {
        DBG_LOG(DRS_MODULE, "DRS init completed.");
    }
    else
    {
        DBG_ERR(DRS_MODULE, "DRS init failure.");
    }

    return status;
}

void drs_deinit(void)
{
    static bool is_deinit = false;

    do
    {
        if (is_deinit)
        {
            break;
        }

        is_deinit = true;
        vQueueDelete(data_record_queue_handle);
        vTaskDelete(data_record_task_handle);
    } while (0);

    DBG_LOG(DRS_MODULE, "DRS deinit completed.");
}

static void data_record_task(void *arg)
{
    data_record_t new_data_record;
    cbuf_handle_t cbuf = circular_buf_get_handle();
    DBG_LOG(DRS_MODULE, "Data Record task started!");
    static RV_t is_power_on = RV_FAILURE;

    // cmp_test();
    // lz4_test();
    //miniz_test();

    for (;;)
    {
        if (RV_FAILURE == is_power_on)
        {
          is_power_on = sd_card_internal_evt_handler(SYS_EVT_POWER_ON);
        }
        
        if (RV_SUCCESS == get_msg_from_drs_queue(&new_data_record))
        {
            // We have a new data record. Lets store it in circular buffer
            circular_buf_put(cbuf, new_data_record);
            // and send data to sd card queue for storing
            sd_card_data_record_handler(new_data_record);
        }

        switch (drs_status.dump_state)
        {
            case DRS_DATA_DUMP_IDLE:
            {
                if (drs_status.max_records <= circular_buf_size(cbuf))
                {
                    DBG_LOG(DRS_MODULE, "Time to dump data records...");

                    drs_dump_prepare(dump_buffer, DRS_DUMP_BUFFER_SIZE);
                    drs_status.dump_state = DRS_DATA_DUMP_READY;
                    DBG_LOG(DRS_MODULE, "Test dump buffer is ready");
                }
            }
            break;

            case DRS_DATA_DUMP_READY:
            {
                drs_status.dump_state = DRS_DATA_DUMP_SENT; // TODO: remove, TEMPORARY!!!
                uint32_t compression_len = 0;

                memset(compr_buffer, 0, DRS_DUMP_BUFFER_SIZE);

                RV_t status = data_compresing(dump_buffer, compr_buffer, &compression_len);
                if (RV_SUCCESS == status)
                {
                  DBG_LOG(DRS_MODULE, "Data compression successfully");
                }
                // Doing nothing. Waiting when network task will start processing the dump buffer 
            }
            break;

            case DRS_DATA_DUMP_SENDING:
            {
                // Doint nothing. Waiting when network task will complete sending the dump buffer
            }
            break;

            case DRS_DATA_DUMP_SENT:
            {
                // Network task job is done. We can go to IDLE state;
                DBG_LOG(DRS_MODULE, "Dump buffer is sent.");
                drs_status.dump_state = DRS_DATA_DUMP_IDLE;
            }
            break;

            default:
            {
            	DBG_ERR(DRS_MODULE, "Invalid DRS data dump state -> %d", drs_status.dump_state);
            }
            break;

        }
        osDelay(DRS_TASK_DELAY);
    }
}

// NOTE: buf should be a huge size
void drs_dump_prepare(char *buf, uint32_t buf_size)
{
    assert_param(buf);

    static unsigned int txn_id = 0;
    char tmp_buf[DRS_TEMP_DUMP_BUFFER_SIZE];
    data_record_t first_data_record;
    data_record_t next_data_record;
    cbuf_handle_t cbuf = circular_buf_get_handle();
    uint16_t dev_id = 0;

    // Clear buf to be sure that we don't have any artefacts
    memset(buf, 0, buf_size);

    // Get first data record to know the very first timestamp
    circular_buf_get(cbuf, &first_data_record);

    get_device_id(&dev_id);

    snprintf(buf, DRS_DUMP_BUFFER_SIZE, "dev=%X;\r\nfw=%X.%X.%X;\r\ntxn=%X;\r\nSTART;\r\nlogt=%X;\r\n", dev_id,
                                                                                                        TM_FW_VERSION_MAJOR,
                                                                                                        TM_FW_VERSION_MINOR,
                                                                                                        TM_FW_VERSION_BUILD,
                                                                                                        txn_id, (unsigned int)first_data_record.timestamp);
    if (DATA_REC_RD_TYPE_CAN == first_data_record.record_type)
    {
        snprintf(tmp_buf, DRS_TEMP_DUMP_BUFFER_SIZE, "d%X.c%X[%X]=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,td=0;\r\n", (unsigned int)first_data_record.payload.can.slot_id,
                                                                                                                        (unsigned int)first_data_record.payload.can.can_id,
                                                                                                                        (unsigned int)first_data_record.payload.can.msg_id,
                                                                                                                        (unsigned int)first_data_record.payload.can.data[0],
                                                                                                                        (unsigned int)first_data_record.payload.can.data[1],
                                                                                                                        (unsigned int)first_data_record.payload.can.data[2],
                                                                                                                        (unsigned int)first_data_record.payload.can.data[3],
                                                                                                                        (unsigned int)first_data_record.payload.can.data[4],
                                                                                                                        (unsigned int)first_data_record.payload.can.data[5],
                                                                                                                        (unsigned int)first_data_record.payload.can.data[6],
                                                                                                                        (unsigned int)first_data_record.payload.can.data[7]);
    }
    else if (DATA_REC_RD_TYPE_GPS == first_data_record.record_type)
    {
        snprintf(tmp_buf, DRS_TEMP_DUMP_BUFFER_SIZE, "gps=%.7f,%.7f,%.1f,%.1f,%.1f,td=0;\r\n", first_data_record.payload.gps.latitude,
                                                                                                first_data_record.payload.gps.longtitude,
                                                                                                first_data_record.payload.gps.altitude,
                                                                                                first_data_record.payload.gps.speed,
                                                                                                first_data_record.payload.gps.course);
    }
    else if (DATA_REC_RD_TYPE_GPIO == first_data_record.record_type)
    {
        snprintf(tmp_buf, DRS_TEMP_DUMP_BUFFER_SIZE, "gpio=%d,%d,%d,%d,%d,td=0;\r\n",first_data_record.payload.gpio.io_pin,
                                                                                     first_data_record.payload.gpio.pin_type,
                                                                                     first_data_record.payload.gpio.PinState,
                                                                                     first_data_record.payload.gpio.gpio_bhwr,
                                                                                     first_data_record.payload.gpio.timeout); 
    }
    else if (DATA_REC_RD_TYPE_ADC == first_data_record.record_type)
    {
        snprintf(tmp_buf, DRS_TEMP_DUMP_BUFFER_SIZE, "adc=%d,%.3f,%d,%d,td=0;\r\n", first_data_record.payload.gpio.io_pin,
                                                                                    first_data_record.payload.gpio.adc_val,
                                                                                    first_data_record.payload.gpio.gpio_bhwr,
                                                                                    first_data_record.payload.gpio.timeout); 
    }    
    strcat(buf, tmp_buf);

    for (uint32_t i = 0; i < (drs_status.max_records - 1); i++)
    {
        if (0 != circular_buf_get(cbuf, &next_data_record))
        {
            break;
        }

        if (DATA_REC_RD_TYPE_CAN == next_data_record.record_type)
        {
            snprintf(tmp_buf, DRS_TEMP_DUMP_BUFFER_SIZE, "d%X.c%X[%X]=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,td=%X;\r\n", (unsigned int)next_data_record.payload.can.slot_id,
                                                                                                                            (unsigned int)next_data_record.payload.can.can_id,
                                                                                                                            (unsigned int)next_data_record.payload.can.msg_id,
                                                                                                                            (unsigned int)next_data_record.payload.can.data[0],
                                                                                                                            (unsigned int)next_data_record.payload.can.data[1],
                                                                                                                            (unsigned int)next_data_record.payload.can.data[2],
                                                                                                                            (unsigned int)next_data_record.payload.can.data[3],
                                                                                                                            (unsigned int)next_data_record.payload.can.data[4],
                                                                                                                            (unsigned int)next_data_record.payload.can.data[5],
                                                                                                                            (unsigned int)next_data_record.payload.can.data[6],
                                                                                                                            (unsigned int)next_data_record.payload.can.data[7],
                                                                                                                            (unsigned int)(next_data_record.timestamp - first_data_record.timestamp));
        }
        else if (DATA_REC_RD_TYPE_GPS == next_data_record.record_type)
        {
            snprintf(tmp_buf, DRS_TEMP_DUMP_BUFFER_SIZE, "gps=%.7f,%.7f,%.1f,%.1f,%.1f,td=%X;\r\n", next_data_record.payload.gps.latitude,
                                                                                                     next_data_record.payload.gps.longtitude,
                                                                                                     next_data_record.payload.gps.altitude,
                                                                                                     next_data_record.payload.gps.speed,
                                                                                                     next_data_record.payload.gps.course,
                                                                                                     (unsigned int)(next_data_record.timestamp - first_data_record.timestamp));
        }
        else if (DATA_REC_RD_TYPE_GPIO == next_data_record.record_type)
        {
            snprintf(tmp_buf, DRS_TEMP_DUMP_BUFFER_SIZE, "gpio=%d,%d,%d,%d,%d,td=%X;\r\n",next_data_record.payload.gpio.io_pin,
                                                                                          next_data_record.payload.gpio.pin_type,
                                                                                          next_data_record.payload.gpio.PinState,
                                                                                          next_data_record.payload.gpio.gpio_bhwr,
                                                                                          next_data_record.payload.gpio.timeout,
                                                                                          (unsigned int)(next_data_record.timestamp - first_data_record.timestamp)); 
        }
        else if (DATA_REC_RD_TYPE_ADC == next_data_record.record_type)
        {
            snprintf(tmp_buf, DRS_TEMP_DUMP_BUFFER_SIZE, "adc=%d,%.3f,%d,%d,td=%X;\r\n",next_data_record.payload.gpio.io_pin,
                                                                                        next_data_record.payload.gpio.adc_val,
                                                                                        next_data_record.payload.gpio.gpio_bhwr,
                                                                                        next_data_record.payload.gpio.timeout,
                                                                                        (unsigned int)(next_data_record.timestamp - first_data_record.timestamp)); 
        }        
        strcat(buf, tmp_buf);
    }

    char end_string[] = "END;\r\n";
    uint32_t address = strlen(buf);
    for (size_t i = 0; i < strlen(end_string); i++)
    {
      buf[address] =  end_string[i];
      address ++;
    }
    //strcat(buf, "END;\r\n");

    txn_id++;
}

drs_data_dump_state_t drs_get_data_dump_state(void)
{
    return drs_status.dump_state;
}

void drs_set_data_dump_state(drs_data_dump_state_t state)
{
    drs_status.dump_state = state;
}

char *drs_get_data_dump_str_buffer(void)
{
    return dump_buffer;
}

// Circular buffer stuff...
// Should be in the end of a file
static cbuf_handle_t circular_buf_get_handle(void)
{
    return (&data_record_mem_buffer);
}

static bool circular_buf_empty(cbuf_handle_t me)
{
	assert_param(me);

	return (!me->full && (me->head == me->tail));
}

size_t circular_buf_size(cbuf_handle_t me)
{
	assert_param(me);

	size_t size = DRS_CIRC_BUFFER_SIZE;

	if(!me->full)
	{
		if(me->head >= me->tail)
		{
			size = (me->head - me->tail);
		}
		else
		{
			size = (DRS_CIRC_BUFFER_SIZE + me->head - me->tail);
		}
	}

	return size;
}

static void advance_pointer(cbuf_handle_t me)
{
	assert_param(me);

	if(me->full)
   	{
		if (++(me->tail) == DRS_CIRC_BUFFER_SIZE) 
		{ 
			me->tail = 0;
		}
	}

	if (++(me->head) == DRS_CIRC_BUFFER_SIZE) 
	{ 
		me->head = 0;
	}
	me->full = (me->head == me->tail);
}

static void retreat_pointer(cbuf_handle_t me)
{
	assert_param(me);

	me->full = false;
	if (++(me->tail) == DRS_CIRC_BUFFER_SIZE) 
	{ 
		me->tail = 0;
	}
}

static void circular_buf_put(cbuf_handle_t me, data_record_t data)
{
	assert_param(me);

    memcpy(&me->buffer[me->head], &data, sizeof(data_record_t));

    advance_pointer(me);
}

static int circular_buf_get(cbuf_handle_t me, data_record_t * data)
{
    assert_param(me && data && me->buffer);

    int r = -1;

    if(!circular_buf_empty(me))
    {
        memcpy(data, &me->buffer[me->tail], sizeof(data_record_t));
        retreat_pointer(me);

        r = 0;
    }

    return r;
}

#if 0
static void circular_buf_reset(cbuf_handle_t me)
{
    assert_param(me);

    memset(me->buffer, 0, sizeof(me->buffer));
    me->head = 0;
    me->tail = 0;
    me->full = false;
}

static int circular_buf_put2(cbuf_handle_t me, data_record_t data)
{
    int r = -1;

    assert_param(me);

    if(!circular_buf_full(me))
    {
        memcpy(&me->buffer[me->head], &data, sizeof(data_record_t));
        advance_pointer(me);
        r = 0;
    }

    return r;
}

static bool circular_buf_full(cbuf_handle_t me)
{
	assert_param(me);

	return me->full;
}
#endif

RV_t drs_get_data_record(uint32_t data_record_num, data_record_t *data_record, uint8_t erase_flag)
{
  RV_t status = RV_FAILURE;
  cbuf_handle_t cbuf = circular_buf_get_handle();

  if (circular_buf_size(cbuf) >= data_record_num)
  {
    memcpy(data_record, &cbuf->buffer[data_record_num] ,sizeof(data_record_t));
    status = RV_SUCCESS;
    if (erase_flag)
    {
      memset(&cbuf->buffer[data_record_num], 0, sizeof(data_record_t));
    }
  }
  return status;
}
///////////////////////////
RV_t device_id_validator(uint8_t *dev_id)
{
  RV_t status = RV_FAILURE;

  if (TM_DEVICE_ID_LEN >= strlen(dev_id))
  {
    status = RV_SUCCESS;
  }
  
  return status;
}

static RV_t flash_get_device_id(uint16_t  *dev_id)
{
  RV_t status = RV_FAILURE;
  uint8_t data[TM_DEVICE_ID_LEN] = {0};

  status = qspi_mngr_get_data(data, FLASH_ADDR_ID, TM_DEVICE_ID_LEN);

  *dev_id = strtol(data, NULL, 16);

  return status;
}

RV_t set_device_id(uint8_t  *data)
{
  RV_t status = RV_FAILURE;
  qspi_data_t id_data = {0};

  if (RV_SUCCESS == device_id_validator(data))
  {
    id_data.len = strlen(data);
    id_data.data = data;
    id_data.address = FLASH_ADDR_ID;

    status = qspi_mngr_set_data(&id_data);
    device_id = strtol(data, NULL, 16);
  }

  return status;
}

void get_device_id(uint16_t  *dev_id)
{
  *dev_id = device_id;
}

RV_t init_device_id(void)
{
  RV_t status = RV_FAILURE;
  uint16_t temp_id = 0;

  status = flash_get_device_id(&temp_id);
  if (RV_SUCCESS == status)
  {
    if ((temp_id >= TM_DEVICE_ID_MIN) && (temp_id <= TM_DEVICE_ID_MAX))
    {
      device_id = temp_id;
    }
    else
    {
      device_id = TM_DEVICE_ID_DEF;
    }
  }
  return status;
}

RV_t drs_set_rapid_mode(drs_rapid_mode_t rm_data)
{
  RV_t status = RV_FAILURE;
  //memcpy(&rapid_mode_data, &rm_data, sizeof(drs_rapid_mode_t));

  rapid_mode_data.rapid_mode_state = rm_data.rapid_mode_state;
  rapid_mode_data.rapid_mode_freq = rm_data.rapid_mode_freq * 1000; //convert sec to millisec
  rapid_mode_data.rapid_mode_timeout = rm_data.rapid_mode_timeout * 1000; // //convert sec to millisec

  status = RV_SUCCESS;
  return status;
}

RV_t drs_get_rapid_mode(drs_rapid_mode_t *rm_data)
{
  RV_t status = RV_FAILURE;
  //memcpy(rm_data, &rapid_mode_data, sizeof(drs_rapid_mode_t));

  rm_data->rapid_mode_state =   rapid_mode_data.rapid_mode_state;
  rm_data->rapid_mode_freq =    rapid_mode_data.rapid_mode_freq / 1000; //convert millisec to sec
  rm_data->rapid_mode_timeout = rapid_mode_data.rapid_mode_timeout / 1000; // //convert millisec to sec

  status = RV_SUCCESS;
  return status;
}


RV_t flash_set_drs_collection_data(drs_telemetry_conf_t *collect_data)
{
  RV_t status = RV_FAILURE;
  qspi_data_t data = {0};
 
  data.len = sizeof(drs_telemetry_conf_t);
  data.data = (uint8_t*)collect_data;
  data.address = FLASH_ADDR_DRS_COLLECT_TYPE;
  status = qspi_mngr_set_data(&data);

  if (RV_SUCCESS == status)
  {
    memcpy(&drs_collection_data, collect_data, sizeof(drs_telemetry_conf_t));
  }
  
  return status;
}

RV_t flash_get_drs_collection_data(drs_telemetry_conf_t *collect_data)
{
  RV_t status = RV_FAILURE;

  uint16_t size = 0;
  size =  sizeof(drs_telemetry_conf_t);

  status = qspi_mngr_get_data((uint8_t*)collect_data, FLASH_ADDR_DRS_COLLECT_TYPE, sizeof(drs_telemetry_conf_t));

  return status;
}

RV_t get_drs_collection_data(drs_telemetry_conf_t *collect_data)
{
  RV_t status = RV_FAILURE;

  memcpy(collect_data, &drs_collection_data, sizeof(drs_telemetry_conf_t));
  status = RV_SUCCESS;

  return status;

}

RV_t init_drs_collection_data(void)
{
  RV_t status = RV_FAILURE;
  drs_telemetry_conf_t drs_coll_data = {0};

  status = flash_get_drs_collection_data(&drs_coll_data);
  if (RV_SUCCESS == status)
  {
    memcpy(&drs_collection_data, &drs_coll_data, sizeof(drs_telemetry_conf_t));
  }

  return status;
}
