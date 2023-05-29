#ifndef CLI_CMD_PRIVATE_H
#define CLI_CMD_PRIVATE_H

#include <string.h>
#include "cli_cmd.h"
/******************************************************************************/ 
/*                              DEFINES                                       */ 
/******************************************************************************/
#define CLI_CMD_CAUNT (sizeof(cmd) / sizeof(cli_cmd_t))
#define CLI_CMD_SET(cmd, cb, hlp) \
  { \
    .command = cmd, \
    .func = cb, \
    .help = hlp, \
  } \

// use for debug cli commmands
#define CLI_PRINT_ARGS(argc, argv) \
  do{ \
    log_trace("argc: %d\n", argc); \
    for(uint8_t i = 0; i < argc; i++) { \
      log_trace("%s", argv[i]); \
    } \
  } while(0)
/******************************************************************************/ 
/*                          FUNCTION PROTOTYPES                               */ 
/******************************************************************************/
// system commands
int cli_sys(int argc, char **argv);
// commands to control memory
int cli_mem_init(int argc, char **argv);
int cli_mem_read(int argc, char **argv);
int cli_mem_write(int argc, char **argv);
int cli_mem_erase(int argc, char **argv);
int cli_mem_deinit(int argc, char **argv);

// BSP LED
int cli_led(int argc, char **argv);
// BSP PWM
int cli_pwm(int argc, char **argv);
// BSP UART
int cli_uart(int argc, char **argv);
// BSP sbus
int cli_sbus(int argc, char **argv);
// BSP radio
int cli_radio(int argc, char **argv);


#endif //CLI_CMD_PRIVATE_H
