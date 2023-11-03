#include <string.h>
#include "drs.h"
#include "logs.h"
#include "flash_common.h"
#include "device_cfg.h"
#include "qspi_mngr.h"
#include "sd_card_mngr.h"
#include "data_compressor.h"
#include "cli_mngr.h"
#include "lte_gps_control.h"
#include "mem_helper.h"
#include "sys_evt_mngr.h"

#define DRS_TASK_DELAY                     1
#define DRS_CIRC_BUFFER_SIZE               150000
#define DRS_MAX_DUMP_RECORDS_NUM		   50000

#define DRS_TEST_RECORDS_TO_DUMP_COUNT     100

#define DRS_DEFAULT_TELEMETRY_COLLECT_TYPE DRS_TELEMETRY_COLLECTION_BY_NUMBER
#define DRS_DEFAULT_TELEMETRY_CONF_SIZE    1000
#define DRS_DEFAULT_TELEMETRY_CONF_TIME    300

#if DATA_COMPRESSING_USE_COMPRESSION
// This value is manually calculated based on miniz compression algorithm
// Must be reviewed and changed in case of changing the compression algorithm or data dump format
#define ESTIMATED_COMPRESSION_RATIO        (8)
#else
#define ESTIMATED_COMPRESSION_RATIO        (1)
#endif

// WARNING: In case of changing of format of DR dump these values must be reviewed! 
#define SINGLE_DATA_RECORD_MAX_SIZE        70 
#define DATA_RECORD_HEADER_MAX_SIZE        100
#define DATA_RECORD_TAIL_MAX_SIZE          60

#define MAX_LEN_DATA_SEND                  ((128 * 1024) - 1024) // MAX value for AWS MQTT = 128KB. 1KB is reserved

#define MAX_DATA_RECORDS_TO_SEND           (((MAX_LEN_DATA_SEND - DATA_RECORD_HEADER_MAX_SIZE - DATA_RECORD_TAIL_MAX_SIZE) / SINGLE_DATA_RECORD_MAX_SIZE) * ESTIMATED_COMPRESSION_RATIO)
#define DRS_SEGMENT_DEFAULT                (1)

#if ENABLE_PRINT_DRS_COL_STAT
#define PRINT_DRS_COL_STAT_TIMEOUT         (20 * configTICK_RATE_HZ)
#define PRINT_DRS_STAT_STR_MAX_LEN         200
#endif

#define DRS_MODULE                         "DRSM"

static uint16_t device_id = TM_DEVICE_ID_DEF;
static drs_rapid_mode_t rapid_mode_data = {0};
static uint8_t device_name[DRS_DEVICE_NAME_MAX_LEN] = TM_DEVICE_NAME;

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
__attribute__((section("sdram_block"))) static char sdram_dump_buffer[DRS_DUMP_BUFFER_SIZE] = { 0 };
__attribute__((section("sdram_block"))) static char sdram_compr_buffer[DRS_DUMP_BUFFER_SIZE] = { 0 };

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
    size_t num_to_delete;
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
/// Retrieve a blob from a buffer without erasing it
/// NOTE: size of data should be equal or more than num
static size_t circular_buf_get_blob(cbuf_handle_t me, size_t num, data_record_t * data);
/// Erase records after circular_buf_get_blob
static int circular_buf_erase_records(cbuf_handle_t me);
/// Abord erasing of circular buffer (clear need_to_delete variable)
static int circular_buf_abort_erasing(cbuf_handle_t me);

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
    assert_param(msg_ptr != NULL);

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

        // Set drs_status internal pointers to actual memory and set helpers variables
        drs_status.dump_buf = sdram_dump_buffer;
        drs_status.dump_buf_size = sizeof(sdram_dump_buffer);
        drs_status.compr_buf = sdram_compr_buffer;
        drs_status.compr_buf_size = sizeof(sdram_compr_buffer);
        drs_status.dump_str_len = 0;

        drs_status.dump_buf_status.target_segment = 1;

        // Set all buffers
        memset(sdram_dump_buffer, 0, sizeof(sdram_dump_buffer));
        memset(sdram_compr_buffer, 0, sizeof(sdram_compr_buffer));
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

    uint32_t ticks = 0; 
    uint32_t watchdog_prev_time = 0;

#if ENABLE_PRINT_DRS_COL_STAT
    uint32_t drs_col_stat_last_ticks = 0;
#endif

    // These functions are designed for testing purposes only
    // cmp_test();
    // lz4_test();
    // miniz_test();

    for (;;)
    {
        ticks = xTaskGetTickCount();

#if USING_IWDT
        if (watchdog_prev_time > pdTICKS_TO_MS(ticks))
        {
            watchdog_prev_time = 0; 
        }

        if ((watchdog_prev_time + IWDT_DELAY_MS) <= (pdTICKS_TO_MS(ticks)))
        {
            watchdog_prev_time = pdTICKS_TO_MS(ticks);
            pet_watchdog();
        }      
#endif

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

#if ENABLE_PRINT_DRS_COL_STAT
        if ((ticks - drs_col_stat_last_ticks) >= PRINT_DRS_COL_STAT_TIMEOUT)
        {
            drs_col_stat_last_ticks = ticks;

            size_t circ_buf_size = circular_buf_size(cbuf);
            DBG_LOG(DRS_MODULE, "Circ buf size - %d", circ_buf_size);

            // Print statistics based on current mode
            if (drs_status.rm_state.state)
            {
                // TODO: додати вивід статистики по RM
            }
            else if (drs_status.telemetry_conf.telemetry_collect_type == DRS_TELEMETRY_COLLECTION_BY_TIME)
            {

                uint32_t sec_to_dump = ((drs_status.telemetry_conf.telemetry_conf_data * configTICK_RATE_HZ) - (ticks - drs_status.dump_ctx.last_dump_ticks)) / configTICK_RATE_HZ;
                DBG_LOG(DRS_MODULE, "Sec to dump = %d", sec_to_dump);
            }
        }
#endif

        switch (drs_status.dump_state)
        {
            case DRS_DATA_DUMP_IDLE:
            {
                if (drs_status.rm_state.state)
                {
                    if (ticks < drs_status.rm_state.last_dump_ticks)
                    {
                        drs_status.rm_state.last_dump_ticks = 0;
                    }
                    if ((ticks - drs_status.rm_state.last_dump_ticks) >= (rapid_mode_data.rapid_mode_freq * configTICK_RATE_HZ))
                    {
                        drs_status.rm_state.last_dump_ticks = ticks;
                        drs_status.rm_state.curr_time += rapid_mode_data.rapid_mode_freq;
                        if (drs_status.rm_state.curr_time >= rapid_mode_data.rapid_mode_timeout)
                        {
                            // Stop rapid mode for next iteration
                            drs_status.rm_state.state = 0;
                            drs_status.rm_state.curr_time = 0;

                            DBG_LOG(DRS_MODULE, "Rapid mode disabled");
                        }

                        drs_status.dump_ctx.records_to_dump = circular_buf_size(cbuf);
                        drs_status.dump_ctx.records_left = drs_status.dump_ctx.records_to_dump;
                        if (drs_status.dump_ctx.records_to_dump > 0)
                        {
                            drs_status.dump_ctx.need_to_dump = true;
                        }
                    }
                }
                // Regular mode part
                else
                {
                    if (drs_status.telemetry_conf.telemetry_collect_type == DRS_TELEMETRY_COLLECTION_BY_NUMBER)
                    {
                        if (drs_status.telemetry_conf.telemetry_conf_data <= circular_buf_size(cbuf))
                        {
                            drs_status.dump_ctx.last_dump_ticks = ticks;
                            drs_status.dump_ctx.records_to_dump = drs_status.telemetry_conf.telemetry_conf_data;
                            drs_status.dump_ctx.records_left = drs_status.dump_ctx.records_to_dump;
                            drs_status.dump_ctx.need_to_dump = true;
                        }
                    }
                    else if (drs_status.telemetry_conf.telemetry_collect_type == DRS_TELEMETRY_COLLECTION_BY_TIME)
                    {
                        if (ticks < drs_status.dump_ctx.last_dump_ticks)
                        {
                            drs_status.dump_ctx.last_dump_ticks = 0;
                        }
                        if ((ticks - drs_status.dump_ctx.last_dump_ticks) >= (drs_status.telemetry_conf.telemetry_conf_data * configTICK_RATE_HZ))
                        {
                            drs_status.dump_ctx.last_dump_ticks = ticks;
                            drs_status.dump_ctx.records_to_dump = circular_buf_size(cbuf);
                            drs_status.dump_ctx.records_left = drs_status.dump_ctx.records_to_dump;
                            if (drs_status.dump_ctx.records_to_dump > 0)
                            {
                                drs_status.dump_ctx.need_to_dump = true;
                            }
                        }
                    }
                }

                // Preparing data records if necessary
                if (drs_status.dump_ctx.need_to_dump)
                {
                    DBG_LOG(DRS_MODULE, "Time to prepare data records...");

                    drs_status.dump_buf_status.target_segment = 0;
                    if (drs_status.dump_ctx.records_to_dump > MAX_DATA_RECORDS_TO_SEND)
                    {
                        drs_status.dump_buf_status.segments_of_dump = drs_status.dump_ctx.records_to_dump / MAX_DATA_RECORDS_TO_SEND;
                        if (drs_status.dump_ctx.records_to_dump % MAX_DATA_RECORDS_TO_SEND)
                        {
                            drs_status.dump_buf_status.segments_of_dump++;
                        }
                        drs_status.dump_buf_status.records_in_segment = drs_status.dump_ctx.records_to_dump / drs_status.dump_buf_status.segments_of_dump;
                    }
                    else
                    {
                        drs_status.dump_buf_status.segments_of_dump = 1;
                        drs_status.dump_buf_status.records_in_segment = drs_status.dump_ctx.records_to_dump;
                    }

                    drs_status.dump_ctx.need_to_dump = false;

                    drs_status.dump_state = DRS_DATA_DUMP_PREPARE;
                }
            }
            break;

            case DRS_DATA_DUMP_PREPARE:
            {
                uint32_t records_to_prepare = 0;
                if (drs_status.dump_buf_status.records_in_segment > drs_status.dump_ctx.records_left)
                {
                    records_to_prepare = drs_status.dump_ctx.records_left;
                }
                else
                {
                    records_to_prepare = drs_status.dump_buf_status.records_in_segment;
                }

                drs_status.dump_str_len = drs_dump_segment_prepare(records_to_prepare, drs_status.dump_buf, drs_status.dump_buf_size, drs_status.compr_buf, drs_status.compr_buf_size);
                
                drs_status.dump_state = DRS_DATA_DUMP_READY;

                DBG_LOG(DRS_MODULE, "Dump is ready");
            }
            break;

            case DRS_DATA_DUMP_READY:
            {
                // Doing nothing. Waiting when network task will start processing the dump buffer 
            }
            break;

            case DRS_DATA_DUMP_SENDING:
            {
                // Doing nothing. Waiting when network task will complete sending the dump buffer
            }
            break;

            case DRS_DATA_DUMP_SENT:
            {
                if (0 != circular_buf_erase_records(cbuf))
                {
                    DBG_ERR(DRS_MODULE, "Failed to clear cbuf after successfull data dump");
                }

                if (drs_status.dump_ctx.records_left >= drs_status.dump_buf_status.records_in_segment)
                {
                    drs_status.dump_ctx.records_left -= drs_status.dump_buf_status.records_in_segment;
                }
                else
                {
                    // This was the last one
                    drs_status.dump_ctx.records_left = 0;
                }
                 
                drs_status.dump_buf_status.target_segment++;

                if ((drs_status.dump_buf_status.target_segment < drs_status.dump_buf_status.segments_of_dump) &&
                	(drs_status.dump_ctx.records_left > 0))
                {
                    DBG_LOG(DRS_MODULE, "Dump buffer segment %d is sent.", drs_status.dump_buf_status.target_segment);

                    drs_status.dump_state = DRS_DATA_DUMP_PREPARE;
                }
                else
                {
                    DBG_LOG(DRS_MODULE, "Dump buffer is sent.");

                    drs_status.dump_buf_status.segments_of_dump = 0;
                    drs_status.dump_buf_status.records_in_segment = 0;
                    drs_status.dump_buf_status.target_segment = 0;

                    drs_status.dump_state = DRS_DATA_DUMP_IDLE;
                }
            }
            break;

            case DRS_DATA_DUMP_FAILED:
            {
                drs_status.dump_buf_status.segments_of_dump = 0;
                drs_status.dump_buf_status.records_in_segment = 0;
                drs_status.dump_buf_status.target_segment = 0;

                circular_buf_abort_erasing(cbuf);

                // Network task job is failed. Will try next time
                DBG_ERR(DRS_MODULE, "Dump buffer sending failed. Will try next time...");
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

RV_t drs_get_dump_buf_status(dump_buf_status_t **dump_buf_status)
{
	assert_param(dump_buf_status != NULL);

	*dump_buf_status = &drs_status.dump_buf_status;

	return RV_SUCCESS;
}

uint32_t drs_dump_segment_prepare(uint32_t num_of_records, char *dump_buf, uint32_t dump_buf_size, char *compr_buf, uint32_t compr_buf_size)
{
    assert_param(num_of_records > 0);
    assert_param(dump_buf != NULL);
    assert_param(dump_buf_size > 0);
    assert_param(compr_buf != NULL);
    assert_param(compr_buf_size > 0);

    data_record_t data_record;
    cbuf_handle_t cbuf = circular_buf_get_handle();
    uint16_t dev_id = 0;
    uint32_t dump_str_len = 0;
    uint32_t compress_data_start_idx = 0;
    uint32_t compressed_data_size = 0;
    uint32_t records_to_extract = 0;
    uint32_t total_dump_len = 0;

    // Clear buffers to be sure that we don't have any artefacts
    memset(dump_buf, 0, dump_buf_size);
    memset(compr_buf, 0, compr_buf_size);

    get_device_id(&dev_id);

    dump_str_len = snprintf(dump_buf, dump_buf_size, "MSG.START;\r\n"
                                                    "MSG.TYPE=%X;\r\n"
                                                    "DID=%X;\r\n"
                                                    "IMEI=%s;\r\n"
                                                    "PV=%X.%X.%X;\r\n"
                                                    "LOG.START;\r\n",
                                                    0, //TODO: make an enum of this
                                                    dev_id,
                                                    lte_gps_ctrl_get_imei(),
                                                    COM_PROTOCOL_VER_MAJOR, COM_PROTOCOL_VER_MINOR, COM_PROTOCOL_VER_PATCH);

    // start index of compressed data is equal to the length of recently formatted string of message header + LOG.START;\r\n string
    total_dump_len += dump_str_len;
    compress_data_start_idx = dump_str_len;
    dump_str_len = 0;

    if (0xFFFFFFFF == num_of_records)
    {
        records_to_extract = circular_buf_size(cbuf);
    }
    else
    {
        records_to_extract = num_of_records;
    }

    do
    {
        if (circular_buf_get(cbuf, &data_record))
        {
            // buffer is empty
            break;
        }
        records_to_extract--;

        switch (data_record.record_type)
        {
            case DATA_REC_RD_TYPE_CAN:
            {
                dump_str_len += snprintf(compr_buf + dump_str_len, compr_buf_size - dump_str_len, "DR(%X).C(%X)[%X]=%02X,%02X,%02X,%02X,%02X,%02X,%02X,%02X,T=%d;\r\n",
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
                                                                                                data_record.timestamp);
            }
            break;

            case DATA_REC_RD_TYPE_GPS:
            {
                dump_str_len += snprintf(compr_buf + dump_str_len, compr_buf_size - dump_str_len, "GPS=%.7f,%.7f,%.1f,%.1f,%.1f,T=%d;\r\n",
                                                                                                data_record.payload.gps.latitude,
                                                                                                data_record.payload.gps.longtitude,
                                                                                                data_record.payload.gps.altitude,
                                                                                                data_record.payload.gps.speed,
                                                                                                data_record.payload.gps.course,
                                                                                                data_record.timestamp);
            }
            break;

            case DATA_REC_RD_TYPE_GPIO:
            {
                uint8_t gpi_idx = gpio_mngr_get_io_idx(data_record.payload.gpio.io_pin, GPIO_PIN_WORK_AS_INPUT);

                dump_str_len += snprintf(compr_buf + dump_str_len, compr_buf_size - dump_str_len, "GPI(%X)=%X,T=%d;\r\n",
                                                                                                data_record.payload.gpio.io_pin,
                                                                                                data_record.payload.gpio.PinState,
                                                                                                data_record.timestamp);
            }
            break;

            case DATA_REC_RD_TYPE_ADC:
            {
                uint8_t adc_idx = gpio_mngr_get_io_idx(data_record.payload.gpio.io_pin, GPIO_PIN_WORK_AS_ADC);

                dump_str_len += snprintf(compr_buf + dump_str_len, compr_buf_size - dump_str_len, "ADC(%X)=%.2f,T=%d;\r\n",
                                                                                                data_record.payload.gpio.io_pin,
                                                                                                data_record.payload.gpio.adc_val,
                                                                                                data_record.timestamp);
            }
            break;

            default:
                // This case should never occur
                DBG_ERR(DRS_MODULE, "Invalid data record type - %x", data_record.record_type);

                // This data record will be skipped
            break;
        }
    } while (records_to_extract > 0);

    // Data has been formatted. Let's compress it...
    // compr_buf exists only as helper. All output data will be in dump_buf
    data_compresing(compr_buf, dump_buf + compress_data_start_idx, &compressed_data_size);
    total_dump_len += compressed_data_size;

    // adding compress_data_start_idx and compressed_data_size to dump_buf pointer to attach log ending to a string
    dump_str_len = snprintf(dump_buf + compress_data_start_idx + compressed_data_size, dump_buf_size - (compress_data_start_idx + compressed_data_size),
                            "LOG.END;\r\n"
                            "LOG.SIZE=%X;\r\n"
                            "MSG.END;\r\n",
                            compressed_data_size);

    total_dump_len += dump_str_len;

    return total_dump_len;
}


drs_data_dump_state_t drs_get_data_dump_state(void)
{
    return drs_status.dump_state;
}

void drs_set_data_dump_state(drs_data_dump_state_t state)
{
    drs_status.dump_state = state;
}

void drs_get_data_dump_str_buffer(uint8_t **dump_buf, uint32_t *dump_str_len)
{
    assert_param(dump_buf != NULL);
    assert_param(dump_str_len != NULL);

    *dump_buf = drs_status.dump_buf;
    *dump_str_len = drs_status.dump_str_len;
}

void drs_rapid_mode_enable(uint8_t enable)
{
    assert_param((enable == 0) || (enable == 1));

    const char *state_str[2] = {"disabled", "enabled"};

    drs_status.rm_state.state = enable;
    drs_status.rm_state.curr_time = 0;

    DBG_LOG(DRS_MODULE, "Rapid mode %s", state_str[enable]);
}

RV_t drs_get_data_record(uint32_t data_record_num, data_record_t *data_record, uint8_t erase_flag)
{
  RV_t status = RV_FAILURE;
  cbuf_handle_t cbuf = circular_buf_get_handle();

  if (circular_buf_size(cbuf) >= data_record_num)
  {
    sdrammemcpy(data_record, &cbuf->buffer[data_record_num] ,sizeof(data_record_t));
    status = RV_SUCCESS;
    if (erase_flag)
    {
      memset(&cbuf->buffer[data_record_num], 0, sizeof(data_record_t));
    }
  }
  return status;
}

RV_t device_id_validator(uint8_t *dev_id)
{
  RV_t status = RV_FAILURE;

  if (TM_DEVICE_ID_LEN >= strlen(dev_id))
  {
    for (size_t i = 0; i < strlen(dev_id); i++)
    {
      if(0 != isxdigit(dev_id[i]))
      {
        status = RV_SUCCESS;
      }
      else
      {
        status = RV_FAILURE;
        break;
      }
    }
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

void get_device_name(uint8_t *dev_name)
{
  assert_param(dev_name != NULL);

  memcpy(dev_name, device_name, strlen(device_name));
}

uint8_t* get_device_name_ptr(void)
{
  return device_name;
}

void get_device_id(uint16_t  *dev_id)
{
  *dev_id = device_id;
}

RV_t init_device_id(void)
{
  RV_t status = RV_FAILURE;
  uint16_t temp_id = 0;
  uint8_t id_buffer[DRS_DEVICE_NAME_MAX_LEN] = {0};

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

    snprintf(id_buffer, sizeof(id_buffer), "%X", device_id);
    uint8_t name_cnt = strlen(device_name);

    for (size_t i = 0; i < strlen(id_buffer); i++)
    {
      device_name[name_cnt++] = id_buffer[i];
    } 
  }
  return status;
}

RV_t drs_rapid_mode_checker(drs_rapid_mode_t rm_data)
{
  RV_t status = RV_FAILURE;

  if (((rm_data.rapid_mode_freq % DRS_MIN_RM_FREQ_S) == 0) &&
    (rm_data.rapid_mode_freq >= DRS_MIN_RM_FREQ_S) &&
    (rm_data.rapid_mode_freq <= DRS_MAX_RM_FREQ_S) &&
    (rm_data.rapid_mode_timeout >= DRS_MIN_RM_TIMEOUT_S) &&
    (rm_data.rapid_mode_timeout <= DRS_MAX_RM_TIMEOUT_S))
  {
    status = RV_SUCCESS;
  }
  return status;
}

RV_t drs_set_rapid_mode(drs_rapid_mode_t rm_data)
{
  RV_t status = RV_FAILURE;
 
  if (RV_SUCCESS == drs_rapid_mode_checker(rm_data))
  {
    rapid_mode_data.rapid_mode_freq = rm_data.rapid_mode_freq; 
    rapid_mode_data.rapid_mode_timeout = rm_data.rapid_mode_timeout; 

    status = flash_set_drs_rapid_mode_cfg(&rapid_mode_data);
  }

  return status;
}

RV_t drs_get_rapid_mode(drs_rapid_mode_t *rm_data)
{
  RV_t status = RV_FAILURE;

  rm_data->rapid_mode_freq =    rapid_mode_data.rapid_mode_freq;
  rm_data->rapid_mode_timeout = rapid_mode_data.rapid_mode_timeout;

  status = RV_SUCCESS;
  return status;
}

RV_t flash_set_drs_rapid_mode_cfg(drs_rapid_mode_t *rm_data)
{
  RV_t status = RV_FAILURE;
  qspi_data_t data = {0};

  data.len = sizeof(drs_rapid_mode_t);
  data.data = (uint8_t*)rm_data;
  data.address = FLASH_ADDR_DRS_RAPID_MODE;
  status = qspi_mngr_set_data(&data);

  return status;
}

RV_t flash_get_drs_rapid_mode_cfg(drs_rapid_mode_t *rm_data)
{
  RV_t status = RV_FAILURE;

  status = qspi_mngr_get_data((uint8_t*)rm_data, FLASH_ADDR_DRS_RAPID_MODE, sizeof(drs_rapid_mode_t));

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
    sdrammemcpy(&drs_status.telemetry_conf, collect_data, sizeof(drs_telemetry_conf_t));
  }

  return status;
}

RV_t flash_get_drs_collection_data(drs_telemetry_conf_t *collect_data)
{
  RV_t status = RV_FAILURE;

  status = qspi_mngr_get_data((uint8_t*)collect_data, FLASH_ADDR_DRS_COLLECT_TYPE, sizeof(drs_telemetry_conf_t));

  return status;
}

RV_t get_drs_collection_data(drs_telemetry_conf_t *collect_data)
{
  RV_t status = RV_FAILURE;

  sdrammemcpy(collect_data, &drs_status.telemetry_conf, sizeof(drs_telemetry_conf_t));
  status = RV_SUCCESS;

  return status;
}

RV_t init_drs_nvm_cfg(void)
{
  RV_t status = RV_FAILURE;
  drs_telemetry_conf_t drs_coll_data = {0};
  drs_rapid_mode_t rm_data = {0};

  status = flash_get_drs_collection_data(&drs_coll_data);
  if (RV_SUCCESS == status)
  {
    sdrammemcpy(&drs_status.telemetry_conf, &drs_coll_data, sizeof(drs_telemetry_conf_t));
  }

  // Validate telemetry configuration and set to default if needed 
  if (drs_status.telemetry_conf.telemetry_collect_type >= DRS_TELEMETRY_COLLECTION_COUNT)
  {
    drs_status.telemetry_conf.telemetry_collect_type = DRS_TELEMETRY_COLLECTION_BY_NUMBER;
  }

  if (drs_status.telemetry_conf.telemetry_collect_type == DRS_TELEMETRY_COLLECTION_BY_NUMBER)
  {
    if ((drs_status.telemetry_conf.telemetry_conf_data > DRS_MAX_TELEMETRY_CONF_SIZE) ||
        (drs_status.telemetry_conf.telemetry_conf_data < DRS_MIN_TELEMETRY_CONF_SIZE))
    {
      drs_status.telemetry_conf.telemetry_conf_data = DRS_DEFAULT_TELEMETRY_CONF_SIZE;
    }
  }
  else if (drs_status.telemetry_conf.telemetry_collect_type == DRS_TELEMETRY_COLLECTION_BY_TIME)
  {
    if ((drs_status.telemetry_conf.telemetry_conf_data > DRS_MAX_TELEMETRY_CONF_TIME) ||
        (drs_status.telemetry_conf.telemetry_conf_data < DRS_MIN_TELEMETRY_CONF_TIME))
    {
      drs_status.telemetry_conf.telemetry_conf_data = DRS_DEFAULT_TELEMETRY_CONF_TIME;
    }
  }

  status = flash_get_drs_rapid_mode_cfg(&rm_data);
  if (RV_SUCCESS == status)
  {
    sdrammemcpy(&rapid_mode_data, &rm_data, sizeof(drs_rapid_mode_t));
  }

  // Validate rapid mode configuration and set to default if needed 
  if (((rapid_mode_data.rapid_mode_freq % 10) != 0) ||
      (rapid_mode_data.rapid_mode_freq < 10) ||
      (rapid_mode_data.rapid_mode_freq > 100) ||
      (rapid_mode_data.rapid_mode_timeout < 60) ||
      (rapid_mode_data.rapid_mode_timeout > 600))
  {
     rapid_mode_data.rapid_mode_freq = 10;
     rapid_mode_data.rapid_mode_timeout = 60;
  }

  return status;
}

// Circular buffer stuff...
// Should be in the end of a file
static cbuf_handle_t circular_buf_get_handle(void)
{
    return (&data_record_mem_buffer);
}

static bool circular_buf_empty(cbuf_handle_t me)
{
	assert_param(me != NULL);

	return (!me->full && (me->head == me->tail));
}

static size_t circular_buf_size(cbuf_handle_t me)
{
	assert_param(me != NULL);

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

		if (me->num_to_delete)
		{
			size -= me->num_to_delete;
		}
	}

	return size;
}

static void advance_pointer(cbuf_handle_t me)
{
	assert_param(me != NULL);

	if(me->full)
   	{
        me->tail++;
        if (me->tail == DRS_CIRC_BUFFER_SIZE)
        {
            me->tail = 0;
        }
        if (me->num_to_delete)
        {
            me->num_to_delete--;
        }
	}

    me->head++;
    if (me->head == DRS_CIRC_BUFFER_SIZE)
    {
        me->head = 0;
    }
	me->full = (me->head == me->tail);
}

static void retreat_pointer(cbuf_handle_t me)
{
	assert_param(me != NULL);

	me->full = false;
	if (++(me->tail) == DRS_CIRC_BUFFER_SIZE) 
	{ 
		me->tail = 0;
	}
}

static void circular_buf_put(cbuf_handle_t me, data_record_t data)
{
	assert_param(me != NULL);

    sdrammemcpy(&me->buffer[me->head], &data, sizeof(data_record_t));

    advance_pointer(me);
}

static int circular_buf_get(cbuf_handle_t me, data_record_t * data)
{
    assert_param(me != NULL);
    assert_param(me->buffer != NULL);
    assert_param(data != NULL);

    size_t idx_to_get = 0;
    int r = -1;

    if(!circular_buf_empty(me))
    {
        if (me->num_to_delete)
        {
            if ((me->tail + me->num_to_delete) >= DRS_CIRC_BUFFER_SIZE)
            {
                idx_to_get = (me->tail + me->num_to_delete) - DRS_CIRC_BUFFER_SIZE;
            }
            else
            {
                idx_to_get = me->tail + me->num_to_delete;
            }
        }
        else
        {
            idx_to_get = me->tail;
        }

        sdrammemcpy(data, &me->buffer[idx_to_get], sizeof(data_record_t));

        me->num_to_delete++;

        r = 0;
    }

    return r;
}

// NOTE: size of data should be equal or more than num
static size_t circular_buf_get_blob(cbuf_handle_t me, size_t num, data_record_t * data)
{
    assert_param(me != NULL);
    assert_param(me->buffer != NULL);
    assert_param(data != NULL);
    assert_param(num != 0);

    size_t num_to_extract = 0;
    size_t idx_to_get = 0;

    if (!circular_buf_empty(me))
    {
        size_t size = circular_buf_size(me);
        if (size < num)
        {
            num_to_extract = size;
        }
        else
        {
            num_to_extract = num;
        }

        idx_to_get = me->tail;
        if (me->num_to_delete)
        {
            idx_to_get += me->num_to_delete;
            if (idx_to_get >= DRS_CIRC_BUFFER_SIZE)
            {
                idx_to_get = (me->num_to_delete + me->tail) - DRS_CIRC_BUFFER_SIZE;
            }
        }

        if ((idx_to_get + num) >= DRS_CIRC_BUFFER_SIZE)
        {
            // corner case, when we need to extract buffer which is on the beginning of the CB
            size_t size_to_get = (idx_to_get + num) - DRS_CIRC_BUFFER_SIZE;
            sdrammemcpy(data, &me->buffer[idx_to_get], sizeof(data_record_t) * size_to_get);

            size_t records_left = num - size_to_get;
            sdrammemcpy(data + size_to_get, &me->buffer[0], sizeof(data_record_t) * records_left);
        }
        else
        {
            sdrammemcpy(data, &me->buffer[me->tail], sizeof(data_record_t) * num_to_extract);
        }

        me->num_to_delete += num_to_extract;
    }

    return num_to_extract;
}

static int circular_buf_erase_records(cbuf_handle_t me)
{
    assert_param(me != NULL);
    assert_param(me->buffer != NULL);

    int r = -1;

    if (me->num_to_delete)
    {
        me->full = false;

        if ((me->num_to_delete + me->tail) >= DRS_CIRC_BUFFER_SIZE)
        {
            size_t new_tail = (me->num_to_delete + me->tail) - DRS_CIRC_BUFFER_SIZE;
            me->tail = new_tail;
        }
        else
        {
            me->tail += me->num_to_delete;
        }

        me->num_to_delete = 0;

        r = 0;
    }

    return r;
}

static int circular_buf_abort_erasing(cbuf_handle_t me)
{
    assert_param(me != NULL);
    assert_param(me->buffer != NULL); 

    int r = -1;

    if (me->num_to_delete)
    {
        me->num_to_delete = 0;
    }

    return r;
}

#if 0
static void circular_buf_reset(cbuf_handle_t me)
{
    assert_param(me != NULL);

    memset(me->buffer, 0, sizeof(me->buffer));
    me->head = 0;
    me->tail = 0;
    me->full = false;
}

static int circular_buf_put2(cbuf_handle_t me, data_record_t data)
{
    int r = -1;

    assert_param(me != NULL);

    if(!circular_buf_full(me))
    {
        sdrammemcpy(&me->buffer[me->head], &data, sizeof(data_record_t));
        advance_pointer(me);
        r = 0;
    }

    return r;
}

static bool circular_buf_full(cbuf_handle_t me)
{
	assert_param(me != NULL);

	return me->full;
}
#endif
