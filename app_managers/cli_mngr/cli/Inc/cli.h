#ifndef CLI_H
#define CLI_H

#include <stdint.h>
#include <stddef.h>

/**
 * @brief Console command main function
 * @param argc number of arguments
 * @param argv array with argc entries, each pointing to a zero-terminated string argument
 * @return console command return code, 0 indicates "success"
 */
typedef int (*cli_cmd_func_t)(int argc, char **argv);

typedef struct cli_cmd {
  /**
   * Command name. Must not be NULL, must not contain spaces.
   */
  const char *command;
  /**
   * Command help. This is optional parameter.
   */
  const char *help;
  /**
   * Pointer to a function which implements the command.
   */
  cli_cmd_func_t func;

} cli_cmd_t;

/******************************************************************************/ 
/*                          PUBLIC FUNCTIONS                                  */ 
/******************************************************************************/

/**
 * @brief CLI init
 * 
 * @param cmd pointer to commands array
 * @param caunt commands count
 */
void cli_init(const cli_cmd_t *cmd, size_t caunt);

/**
 * @brief CLI process
 * Should be registered as callback in CDC init
 * 
 */
void cli_process(void);

/**
 * @brief CLI printf
 * Formated print to CLI output
 * 
 * @param str string litera
 * @param ... formating input same as for printf
 */
void cli_printf(char *str, ...);

#endif //CLI_H