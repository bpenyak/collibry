#ifndef PRINT_LOGS_H_
#define PRINT_LOGS_H_

#include "stm32f7xx_hal.h"
#include <sys/stat.h>

void init_print_UART(UART_HandleTypeDef *huart);

int _isatty(int fd);
int _write(int fd, char* ptr, int len);
int _close(int fd);
int _lseek(int fd, int ptr, int dir);
int _read(int fd, char* ptr, int len);
int _fstat(int fd, struct stat* st);

#endif //#ifndef PRINT_LOGS_H_
