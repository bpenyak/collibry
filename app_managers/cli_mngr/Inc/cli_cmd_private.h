#ifndef CLI_CMD_PRIVATE_H
#define CLI_CMD_PRIVATE_H

#include <string.h>
#include "cli_cmd.h"
#include "sdram_mngr.h"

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

int cli_led(int argc, char **argv);
int cli_sdram(int argc, char **argv);
int cli_rst(int argc, char **argv);


#endif //CLI_CMD_PRIVATE_H
