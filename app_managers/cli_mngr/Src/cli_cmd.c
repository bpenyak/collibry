#include "cli_cmd_private.h"  


/******************************************************************************/ 
/*                          FUNCTION PROTOTYPES                               */ 
/******************************************************************************/

/******************************************************************************/ 
/*                              VARIABLES                                     */ 
/******************************************************************************/
static const cli_cmd_t cmd[] = 
{
  CLI_CMD_SET("NOP", cli_sys_nop, "No operation. Command to check communication with the device."), 
  CLI_CMD_SET("RBT", cli_sys_reset, "System reboot"), 
  CLI_CMD_SET("CDF", cli_can_dataslot_filter, "CDF <command> <CAN_dataslot_ID> <CAN_bus_ID> <CAN_msg_ID> <start_bit> <end_bit> <collection_type> <freq>"),
  CLI_CMD_SET("CCB", cli_can_set_speed, "CCB <command> <CAN_bus_ID> <bitrate>"),
  CLI_CMD_SET("SCP", cli_sim_pin_set, "SCP <command> <pin number>"),
  CLI_CMD_SET("CGC", cli_gps_coll_freq, "CGC <command> <freq>"),
  CLI_CMD_SET("APN", cli_apn_set, "APN <command> <new_apn>"),
  CLI_CMD_SET("CIN", cli_internet_number_set, "CIN <command> <number>"),
  CLI_CMD_SET("DID", cli_device_id_set, "DID <command> <device_ID>"),
  CLI_CMD_SET("DAD", cli_delete_all_flash, "Deleting all data from flash memory"),
  CLI_CMD_SET("CDO", cli_configure_dig_output, "CDO <command> <output_ID> <state> <return_type> <timeout>"),
  CLI_CMD_SET("CDI", cli_configure_dig_input, "CDI <command> <input_ID> <return_type> <timeout>"),
  CLI_CMD_SET("CAI", cli_configure_adc_input, "CAI <command> <input_ID> <return_type> <timeout>"),
  CLI_CMD_SET("UCC", cli_upload_client_cert, "Upload Client certificate. UCC <command> <pin_code>"),
  CLI_CMD_SET("URC", cli_upload_root_cert, "Upload Root certificate. URC <command> <pin_code>"),
  CLI_CMD_SET("UPK", cli_upload_private_key, "Upload Private key. UPK <command> <pin_code>"),
  CLI_CMD_SET("DAS", cli_delete_all_flash_settings, "Delete all flash settings. DAS"),
  CLI_CMD_SET("OTW", cli_config_otwc_settings, "OTW <command> <OTWC_dataslot_ID> <CAN_bus_ID> <CAN_msg_request_ID> <CAN_msg_response_ID> <CAN_msg_len> <CAN_msg_payload> <check_resp_state>"),
  CLI_CMD_SET("TMC", cli_telemetry_conf, "TMC <command> <sending_type>,<frequency/num_of_records>;"),
  CLI_CMD_SET("RMC", cli_rapid_mode_conf, "RMC <command> <frequency>,<timeout>;"),
  CLI_CMD_SET("BCU", cli_block_com_uart, "BCU <command> <enable>"),
};

/******************************************************************************/ 
/*                          PUBLIC FUNCTIONS                                  */ 
/******************************************************************************/
const cli_cmd_t * cli_cmd_get_list(void)
{
  return cmd;
}

size_t cli_cmd_get_count(void)
{
  return CLI_CMD_COUNT;
}

/******************************************************************************/ 
/*                          PRIVATE FUNCTIONS                                 */ 
/******************************************************************************/
