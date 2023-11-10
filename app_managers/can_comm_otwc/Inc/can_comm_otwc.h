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
#ifndef __CAN_COMM_OTWC_H__
#define __CAN_COMM_OTWC_H__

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

#define OTWC_LOGS_ENABLE       1
#define OTWC_MSG_TIMEOUT       0

#define OTWC_WAIT_TIME_MS      5000
#define OTWC_CFG_LENGHT        50

#define OTWC_DATA_COMMAND_GET_START_STR  "MSG.START;\r\nMSG.TYPE=2;\r\nDID=%X;\r\nRESP.OTWC=%d,"
#define OTWC_DATA_COMMAND_GET_END_STR    "\r\nMSG.END;\n"
#define OTWC_RESPONSE_BUFFER_LEN         1024

#define OTWC_CAN_DATA_INIT      {    \
  .can_id = OTWC_CAN_ID,             \
  .msg_id = OTWC_REQUEST_ID,         \
  .msg_len = 8,                      \
  .msg_data = {0},                   \
  .datetime = 0,                     \
  .epoch_time = 0,                   \
}

#define OTWC_HNDL_INIT      {          	\
  .config_data = NULL,                	\
  .response_data = OTWC_CAN_DATA_INIT, 	\
  .otwc_record_idx = 0,                	\
  .otwc_status = OTWC_NO_OPERATIONS,    \
}

#define OTWC_CFG_INIT      {            \
  .request_descr = OTWC_CAN_DATA_INIT,  \
  .response_id = 0x00,                  \
  .check_response = false,              \
  .is_init = OTWC_SLOT_NOT_INIT,        \
}

#define OTWC_RESP_DATA_CLEAR(data)             \
  data.can_id = 0x00;                          \
  data.msg_id = 0x00;                          \
  data.msg_len = 8;                            \
  memset(&data.msg_data, 0, CAN_MAX_DATA_LEN); \
  data.epoch_time = 0;                         \

typedef enum 
{
  OTWC_SLOT_NOT_INIT = 0xABCD,
  OTWC_SLOT_INIT = 0xDCBA,
}otwc_slot_setting_init_t;

typedef enum 
{ 
  OTWC_NO_OPERATIONS = 0,
  OTWC_REQUEST_ALLOW,
  OTWC_RESPONSE_ALLOW,
} otwc_status_t;

typedef struct 
{
  uint16_t      slot_id;
  can_data_t    request_descr;
  uint32_t      response_id;
  bool          check_response;
  otwc_slot_setting_init_t          is_init;
}otwc_record_cfg_descr_t;

typedef struct 
{
  otwc_record_cfg_descr_t  *config_data;
  can_data_t              response_data;
  uint16_t                otwc_record_idx; 
  otwc_status_t            otwc_status;
}otwc_handle_t;

typedef void (*can_comm_otwc_cb)(void *p_context);

void otwc_comm_handler(can_data_t data);
RV_t otwc_init(can_comm_otwc_cb callback);
RV_t otwc_deinit(void);
RV_t otwc_get_settings_from_slot(uint16_t setting_idx, otwc_record_cfg_descr_t *otwc_settings);
RV_t otwc_set_settings_to_slot_for_number(uint16_t slot_number, otwc_record_cfg_descr_t settings);
RV_t otwc_delete_settings_from_slot(uint16_t slot_number);
RV_t otwc_delete_all_settings_from_slots(void);
can_number_t otwc_get_can_bus(void);
RV_t otwc_check_response_id(uint32_t msg_id);

void cann_comm_otwc_cb(void *p_context);

RV_t otwc_requested_data(uint8_t config_idx);

RV_t otwc_init_flash_data(void);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_COMM_OTWC_H__ */
