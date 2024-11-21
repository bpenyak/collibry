#ifndef CLI_CMD_PRIVATE_H
#define CLI_CMD_PRIVATE_H

#include <string.h>
#include "cli_cmd.h"
#include "sdram_mngr.h"

/******************************************************************************/ 
/*                              DEFINES                                       */ 
/******************************************************************************/
#define CLI_CMD_COUNT (sizeof(cmd) / sizeof(cli_cmd_t))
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

int cli_sys_reset(int argc, char **argv);
int cli_sys_nop(int argc, char **argv);
int cli_can_dataslot_filter(int argc, char **argv);
int cli_can_set_speed(int argc, char **argv);
int cli_sim_pin_set(int argc, char **argv);
int cli_gps_coll_freq(int argc, char **argv);
int cli_apn_set(int argc, char **argv);
int cli_internet_number_set(int argc, char **argv);
int cli_device_id_set(int argc, char **argv);
int cli_delete_all_flash(int argc, char **argv);
int cli_configure_dig_output(int argc, char **argv);
int cli_configure_dig_input(int argc, char **argv);
int cli_configure_adc_input(int argc, char **argv);
int cli_upload_client_cert(int argc, char **argv);
int cli_upload_root_cert(int argc, char **argv);
int cli_upload_private_key(int argc, char **argv);
int cli_delete_all_flash_settings(int argc, char **argv);
int cli_config_otwc_settings(int argc, char **argv);
int cli_telemetry_conf(int argc, char **argv);
int cli_rapid_mode_conf(int argc, char **argv);
int cli_block_com_uart(int argc, char **argv);

#endif //CLI_CMD_PRIVATE_H
