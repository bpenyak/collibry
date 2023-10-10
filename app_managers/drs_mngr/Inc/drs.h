/**
  ******************************************************************************
  * @file    drs.h
  * @brief   This file contains all the function prototypes for
  *          the drs.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __DRS_H__
#define __DRS_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include "main.h"
#include "common_types.h"
#include "cmsis_os.h"
#include "queue.h"
#include "rtc.h"
#include "can_control_mngr.h"
#include "lte_gps_control.h"
#include "logs.h"
#include "lte_gps_control.h"
#include "gpio_mngr.h"

#define DRS_QUEUE_LENGHT  250
#define DRS_TEMP_DUMP_BUFFER_SIZE       100
#define DRS_DEVICE_NAME_MAX_LEN         30

typedef enum
{
    DRS_DATA_DUMP_TIME_BASED = 0,
    DRS_DATA_DUMP_RECORD_NUM_BASED,

    DRS_DATA_DUMP_TYPE_COUNT
} drs_data_dump_type_t;

typedef enum
{
    DRS_DATA_DUMP_IDLE = 0,
    DRS_DATA_DUMP_READY,
    DRS_DATA_DUMP_SENDING,
    DRS_DATA_DUMP_SENT,
    DRS_DATA_DUMP_FAILED,

    DRS_DATA_DUMP_COUNT
} drs_data_dump_state_t;

typedef struct 
{
    drs_data_dump_type_t  dump_type;

    // Fields for tracking how often we should dump data records
    uint32_t              max_records;
    uint32_t              dump_time_period; //WARNING: functionality is not implemented yet

    // Status fields
    drs_data_dump_state_t dump_state;
    uint32_t              failed_attempt_count; //WARNING: functionality is not implemented yet
    uint32_t              last_failed_attempt_timestamp; //WARNING: functionality is not implemented yet

    // dump string fields
    uint8_t               *dump_buf;
    uint32_t              dump_buf_size;
    uint8_t               *compr_buf;
    uint32_t              compr_buf_size;
    uint32_t              dump_str_len;
} drs_status_t;


typedef enum
{
    DATA_REC_RD_TYPE_CAN = 0,
    DATA_REC_RD_TYPE_GPS,
    DATA_REC_RD_TYPE_GPIO,
    DATA_REC_RD_TYPE_ADC,
    DATA_REC_RD_TYPE_COUNT
} data_record_type_t;

typedef struct
{
    can_number_t   can_id; // can_id
    uint32_t       msg_id;
    uint32_t       slot_id;
    uint8_t        data[CAN_MAX_DATA_LEN];  
} can_payload_t;


typedef struct 
{
    data_record_type_t record_type; // CAN or GPS or GPIO or ADC
    union
    {
        can_payload_t    can;
        gps_parse_data_t gps;
        gpio_data_t      gpio;
        //All default values must be zero
    } payload;
    uint32_t timestamp;
} data_record_t;

typedef struct
{
  bool rapid_mode_state;
  uint32_t rapid_mode_freq;
  uint32_t rapid_mode_timeout;
}drs_rapid_mode_t;

typedef enum
{
  DRS_TELEMETRY_COLLECTION_BY_TIME = 0,
  DRS_TELEMETRY_COLLECTION_BY_NUMBER,
}drs_telemetry_collection_t;

typedef struct
{
  drs_telemetry_collection_t telemetry_collect_type;
  uint32_t telemetry_conf_data;
}drs_telemetry_conf_t;

osMessageQueueId_t get_data_record_queue_hndlr(void);

RV_t drs_init(void);
void drs_deinit(void);
uint32_t drs_dump_prepare(uint32_t num_of_records, char *dump_buf, uint32_t dump_buf_size, char *compr_buf, uint32_t compr_buf_size);
drs_data_dump_state_t drs_get_data_dump_state(void);
void drs_set_data_dump_state(drs_data_dump_state_t state);
RV_t drs_get_data_record(uint32_t data_record_num, data_record_t *data_record, uint8_t erase_flag);
void drs_get_data_dump_str_buffer(uint8_t **dump_buf, uint32_t *dump_str_len);

void get_device_name(uint16_t  *dev_name);
uint8_t* get_device_name_ptr(void);

RV_t device_id_validator(uint8_t *dev_id);
RV_t set_device_id(uint8_t  *data);
void get_device_id(uint16_t  *dev_id);
RV_t init_device_id(void);
RV_t drs_set_rapid_mode(drs_rapid_mode_t rm_data);
RV_t drs_get_rapid_mode(drs_rapid_mode_t *rm_data);
RV_t flash_set_drs_collection_data(drs_telemetry_conf_t *collect_data);
RV_t flash_get_drs_collection_data(drs_telemetry_conf_t *collect_data);
RV_t init_drs_collection_data(void);
RV_t get_drs_collection_data(drs_telemetry_conf_t *collect_data);

#ifdef __cplusplus
}
#endif

#endif /* __DRS_H__ */
