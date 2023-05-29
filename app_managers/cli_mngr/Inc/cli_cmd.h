#ifndef CLI_CMD_H
#define CLI_CMD_H

#include "cli.h"

/******************************************************************************/ 
/*                          FUNCTION PROTOTYPES                               */ 
/******************************************************************************/
const cli_cmd_t * cli_cmd_get_list(void);
size_t cli_cmd_get_count(void);

//void cli_cmd_radio_bind_key(uint8_t *key, pkt_bind_type_t *type);
#endif //CLI_CMD_H
