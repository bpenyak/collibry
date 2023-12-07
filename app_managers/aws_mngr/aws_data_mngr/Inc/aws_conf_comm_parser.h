/**
  ******************************************************************************
  * @file    aws_conf_comm_parser.h
  * @brief   This file contains all the function prototypes for
  *          the aws_conf_comm_parser.c file
  ******************************************************************************
  * @attention
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __AWS_DATA_PARSER__
#define __AWS_DATA_PARSER__

#ifdef __cplusplus
extern "C" {
#endif

#include "aws_data_mngr.h"
#include "common_types.h"

#define CMD_GET_ALL_CAN_SETTINGS                "GET.CAN;"

#define CMD_PARSER_DEVICE_RESP_OK               "OK;\n"
#define CMD_PARSER_DEVICE_RESP_ERR              "ERROR;\n"

#define CMD_PARSER_DEVICE_GET_COLLECT_CONF_RESP "CFG.TM=%d,%d;%s"
#define CMD_PARSER_DEVICE_GET_ADC_RESP          "CFG.ADC%d=%d,%d;%s"
#define CMD_PARSER_DEVICE_GET_GPO_RESP          "CFG.GPO%d=%d,%d,%d;%s"
#define CMD_PARSER_DEVICE_GET_GPI_RESP          "CFG.GPI%d=%d,%d;%s"
#define CMD_PARSER_DEVICE_GET_CAN_SLOT_RESP     "CFG.DR%d=%d,%X,%d,%d,%d,%d;%s"
#define CMD_PARSER_DEVICE_GET_ID_RESP           "CFG.DID=%X;%s"
#define CMD_PARSER_DEVICE_GET_GPS_FREQ_RESP     "CFG.GPS=%d;%s"
#define CMD_PARSER_DEVICE_GET_CAN_SPEED_RESP    "CFG.CAN%d=%d;%s"
#define CMD_PARSER_DEVICE_GET_RAPID_MODE_RESP   "CFG.RM.CONFIG=%d,%d;%s"
#define CMD_PARSER_DEVICE_GET_OTWC_RESP         "CFG.OTWC%d=%d,%X,%X,%d,"

#define GPIO_PIN_MAX_VAL						(GPIO_PinState)2 //GPIO_PIN_MAX_VAL = 2 in the GPIO_PinState enum.

RV_t cmd_parse_data_record(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_device_id(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_can_bitrate(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_gps_freq(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_gpi(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_gpo(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_adc(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_telemetry(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_rapid_mode(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);
RV_t cmd_parse_otwc_data(aws_config_command_string_t *command_string, aws_config_command_t *cmd_storage);


RV_t cmd_set_device_id_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_device_id_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_gps_freq_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_gps_freq_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_can_speed_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_can_speed_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_rapid_mode_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_rapid_mode_cb(aws_config_command_t *cmd_storage, uint8_t *response);


RV_t cmd_set_can_slot_setting_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_can_slot_setting_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_gpi_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_gpi_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_gpo_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_gpo_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_adc_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_adc_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_telemetry_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_telemetry_cb(aws_config_command_t *cmd_storage, uint8_t *response);

RV_t cmd_set_otwc_cb(aws_config_command_t *cmd_storage, uint8_t *response);
RV_t cmd_get_otwc_cb(aws_config_command_t *cmd_storage, uint8_t *response);

#ifdef __cplusplus
}
#endif

#endif /* __AWS_DATA_PARSER__ */
