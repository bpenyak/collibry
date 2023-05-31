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
// BSP LED
  CLI_CMD_SET("led", cli_led, "led [set <number, state> (number 0, 1, 2) (state 0, 1)"),
  CLI_CMD_SET("reset", cli_rst, "System reset"),
  CLI_CMD_SET("sdram", cli_sdram, "sdram [set <address, data> | sdram [get <address, lenght>..NOTE: data separator for set commamd is - \".\""),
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
