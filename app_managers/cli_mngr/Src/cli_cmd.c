#include "cli_cmd_private.h"  


/******************************************************************************/ 
/*                          FUNCTION PROTOTYPES                               */ 
/******************************************************************************/

/******************************************************************************/ 
/*                              VARIABLES                                     */ 
/******************************************************************************/
static const cli_cmd_t cmd[] = 
{
// system commands
//  CLI_CMD_SET("sys", cli_sys, "[ver - fw version | list - task list | reboot - reboot | sn - get serial num | uid - get own uid | reset - factory reset]"),
//  // memory commands
//  CLI_CMD_SET("meminit", cli_mem_init, "memory init"),
//  CLI_CMD_SET("memread", cli_mem_read, "memory read"),
//  CLI_CMD_SET("memwrite", cli_mem_write, "memory write"),
//  CLI_CMD_SET("memerase", cli_mem_erase, "memory erase"),
//  CLI_CMD_SET("memdeinit", cli_mem_deinit, "memory deinit"),
//  CLI_CMD_SET("led", cli_led, "led [set <number, state> | toggle <number> | pat <0, 1, 2>] (number 0, 1) (state 0, 1)"),
  CLI_CMD_SET("NOP", cli_sys_nop, "No operation. Command to check communication with the device."), 
  CLI_CMD_SET("RBT", cli_sys_reset, "System reboot"), 
  CLI_CMD_SET("CDF", cli_can_dataslot_filter, "CDF <command> <CAN_dataslot_ID> <CAN_bus_ID> <CAN_msg_ID> <start_bit> <end_bit> <collection_type> <freq>"),
  CLI_CMD_SET("CCB", cli_can_set_speed, "CCB <command> <CAN_bus_ID> <bitrate>"),
  CLI_CMD_SET("SCP", cli_sim_pin_set, "SCP <command> <pin number>"),
  CLI_CMD_SET("CGC", cli_gps_coll_freq, "CGC <command> <freq>"),
  CLI_CMD_SET("APN", cli_apn_set, "APN <command> <new_apn>"),
  CLI_CMD_SET("CIN", cli_internet_number_set, "CIN <command> <number>"),
  CLI_CMD_SET("DID", cli_device_id_set, "DID <command> <device_ID>"),
  CLI_CMD_SET("GDR", cli_get_data_record, "GDR <record_numer> <erase_flag>"),
  CLI_CMD_SET("DAD", cli_delete_all_flash, "Deleting all deta from flash memory"),
// BSP PWM
//  CLI_CMD_SET("pwm", cli_pwm, "pwm [init <ch, freq> | deinit <ch> | duty <ch, time>] [ch 9,10,11,12,13,14,15,16,17,18,19,20,21] [freq - Hz number] [time - usec]"),
//  // BSP UART
//  CLI_CMD_SET("uart", cli_uart, "uart [init | deinit | p <str>]"),
//  // radio
//  CLI_CMD_SET("radio", cli_radio, "radio [bind | bind <256 HEX key> | bind getkey | bind getuid | bind getfw | bind reset]"),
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
  return CLI_CMD_CAUNT;
}

/******************************************************************************/ 
/*                          PRIVATE FUNCTIONS                                 */ 
/******************************************************************************/
