#ifndef _REMOTE_LOGS_H_
#define _REMOTE_LOGS_H_

#include <stdint.h>
#include <stdbool.h>
#include "common_types.h"

// We will wait till 2KB of data will be available in streambuffer before sending it to remote server
#define REMOTE_LOGS_EXTRACT_BYTES_NUM (1024 * 10)

RV_t remote_logs_init(void);
void remote_logs_write_data(char *str, int len);
void remote_logs_enable(bool enable);
// NOTE: size of *str buffer must be equal or more than REMOTE_LOGS_EXTRACT_BYTES_NUM
int  remote_logs_extract_data(char *str);
void remote_logs_prepare_data(char **str, int *len);

#endif // _REMOTE_LOGS_H_