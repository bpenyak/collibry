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
#define DRS_MIN_TELEMETRY_CONF_SIZE     100
#define DRS_MAX_TELEMETRY_CONF_SIZE     100000
#define DRS_MIN_TELEMETRY_CONF_TIME     100
#define DRS_MAX_TELEMETRY_CONF_TIME     100000

#define DRS_MIN_RM_FREQ_S               10
#define DRS_MAX_RM_FREQ_S               100
#define DRS_MIN_RM_TIMEOUT_S            60
#define DRS_MAX_RM_TIMEOUT_S            600
#define DRS_DUMP_BUFFER_SIZE            1048576
#if DATA_COMPRESSING_USE_COMPRESSION
#define MAX_LEN_DATA_SEND               ((128 * 1024)) //max value for AWS MQTT = 128kb
#else
#define MAX_LEN_DATA_SEND               (60 * 1024) //max value for AWS MQTT = 128kb
#endif //DATA_COMPRESSING_USE_COMPRESSION
#define DATA_RECORD_SIZE                (sizeof(data_record_t))
#define MAX_DATA_RECORDS_TO_SEND        (MAX_LEN_DATA_SEND / DATA_RECORD_SIZE)
#define DRS_SEGMENT_DEFAULT             (1)

typedef enum
{
    DRS_DATA_DUMP_IDLE = 0,
    DRS_DATA_DUMP_READY,
    DRS_DATA_DUMP_SENDING,
    DRS_DATA_DUMP_SENT,
    DRS_DATA_DUMP_FAILED,

    DRS_DATA_DUMP_COUNT
} drs_data_dump_state_t;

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
    can_number_t   can_id;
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
  uint32_t rapid_mode_freq;
  uint32_t rapid_mode_timeout;
} drs_rapid_mode_t;

typedef enum
{
  DRS_TELEMETRY_COLLECTION_BY_NUMBER = 0,
  DRS_TELEMETRY_COLLECTION_BY_TIME,
  DRS_TELEMETRY_COLLECTION_COUNT
} drs_telemetry_collection_t;

typedef struct
{
  drs_telemetry_collection_t telemetry_collect_type;
  uint32_t telemetry_conf_data;
} drs_telemetry_conf_t;

typedef struct
{
  uint8_t state;
  uint32_t curr_time;
  uint8_t start_tim;
} rapid_mode_ctx_t;typedef struct
{
  uint8_t segments_of_dump;
  uint8_t target_segment;
  uint16_t size_of_last_segment;
  uint32_t addr_each_segment[(DRS_DUMP_BUFFER_SIZE / MAX_LEN_DATA_SEND)];

} dump_buf_status_t;

typedef struct
{    drs_telemetry_conf_t  telemetry_conf;

    // Status fields
    drs_data_dump_state_t dump_state;
    rapid_mode_ctx_t      rm_state;

    // dump string fields
    uint8_t               *dump_buf;
    uint32_t              dump_buf_size;
    uint8_t               *compr_buf;
    uint32_t              compr_buf_size;
    uint32_t              dump_str_len;
    dump_buf_status_t     dump_buf_status;
} drs_status_t;

osMessageQueueId_t get_data_record_queue_hndlr(void);

RV_t drs_init(void);
void drs_deinit(void);
uint32_t drs_dump_prepare(uint32_t num_of_records, char *dump_buf, uint32_t dump_buf_size, char *compr_buf, uint32_t compr_buf_size);
drs_data_dump_state_t drs_get_data_dump_state(void);
void drs_set_data_dump_state(drs_data_dump_state_t state);
RV_t drs_get_data_record(uint32_t data_record_num, data_record_t *data_record, uint8_t erase_flag);
void drs_get_data_dump_str_buffer(uint8_t **dump_buf, uint32_t *dump_str_len);
void drs_rapid_mode_enable(uint8_t enable);

void get_device_name(uint8_t *dev_name);
uint8_t* get_device_name_ptr(void);

RV_t device_id_validator(uint8_t *dev_id);
RV_t set_device_id(uint8_t  *data);
void get_device_id(uint16_t  *dev_id);
RV_t init_device_id(void);
RV_t drs_set_rapid_mode(drs_rapid_mode_t rm_data);
RV_t drs_rapid_mode_checker(drs_rapid_mode_t rm_data);
RV_t drs_get_rapid_mode(drs_rapid_mode_t *rm_data);
RV_t flash_set_drs_collection_data(drs_telemetry_conf_t *collect_data);
RV_t flash_get_drs_collection_data(drs_telemetry_conf_t *collect_data);
RV_t flash_set_drs_rapid_mode_cfg(drs_rapid_mode_t *rm_data);
RV_t init_drs_nvm_cfg(void);
RV_t get_drs_collection_data(drs_telemetry_conf_t *collect_data);
RV_t drs_get_dump_buf_status(dump_buf_status_t **dump_buf_status);

#ifdef __cplusplus
}
#endif

#endif /* __DRS_H__ */
