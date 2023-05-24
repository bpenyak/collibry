/**
  ******************************************************************************
  * @file    can_comm_otw.h
  * @brief   This file contains all the function prototypes for
  *          the can_comm_otw.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CAN_COMM_OTW_H__
#define __CAN_COMM_OTW_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */
#include "common_types.h"
#include "cmsis_os.h"
#include "queue.h"
#include "rtc.h"
#include <stdbool.h>
#include "can.h"
#include "can_control_mngr.h"
#include "drs.h"
#include "logs.h"

#define OTW_MSG_TIMEOUT       0

#define OTW_WAIT_TIME_MS      5000
#define OTW_CFG_LENGHT        50

#define OTW_CAN_DATA_INIT      {     \
  .can_id = OTW_CAN_ID,              \
  .msg_id = OTW_REQUEST_ID,          \
  .msg_len = 8,                      \
  .msg_data = {0},                   \
  .datetime = 0,                     \
  .epoch_time = 0,                   \
}

#define OTW_HNDL_INIT      {          \
  .config_data = NULL,                \
  .responce_data = OTW_CAN_DATA_INIT, \
  .otw_record_idx = 0,                \
  .otw_status = OTW_NO_OPERATIONS,    \
}

#define OTW_CFG_INIT      {           \
  .request_descr = OTW_CAN_DATA_INIT, \
  .responce_id = 0x00,                \
  .check_responce = false,            \
  .is_init = false,                   \
}

#define OTW_RESP_DATA_CLEAR(data)              \
  data.can_id = 0x00;                          \
  data.msg_id = 0x00;                          \
  data.msg_len = 8;                            \
  memset(&data.msg_data, 0, CAN_MAX_DATA_LEN); \
  data.epoch_time = 0;                         \

typedef enum 
{ 
  OTW_NO_OPERATIONS = 0,
  OTW_REQUEST_ALLOW,
  OTW_RESPONCE_ALLOW,
} otw_status_t;

typedef struct 
{
  can_data_t    request_descr;
  uint32_t      responce_id;
  bool          check_responce;
  bool          is_init;
}otw_record_cfg_descr_t;

typedef struct 
{
  otw_record_cfg_descr_t  *config_data;
  can_data_t              responce_data;
  uint16_t                otw_record_idx; 
  otw_status_t            otw_status;
}otw_handle_t;

typedef void (*can_comm_otw_cb)(void *p_context);

void otw_comm_handler(can_data_t data);
RV_t otw_init(can_comm_otw_cb callback);
RV_t otw_deinit(void);
RV_t otw_set_settings_to_slot(otw_record_cfg_descr_t settings);
RV_t otw_get_settings_from_slot(uint16_t setting_idx, otw_record_cfg_descr_t *otw_settings);
RV_t otw_delete_settings_from_slot(uint16_t slot_number);
RV_t otw_delete_all_settings_from_slots(void);
can_number_t otw_get_can_bus(void);
RV_t otw_check_responce_id(uint32_t msg_id);

void cann_comm_otw_cb(void *p_context);

RV_t otw_requested_data(uint8_t config_idx);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_COMM_OTW_H__ */
