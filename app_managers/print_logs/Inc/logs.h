#ifndef _LOGS_H_
#define _LOGS_H_

#include <stdio.h>
#include "FreeRTOS.h"
#include "print_logs.h"
#include "main.h"

#if CONFIG_DEBUG_LOGS_COLORS

#define LOG_COLOR_BLACK   "30"
#define LOG_COLOR_RED     "31"
#define LOG_COLOR_GREEN   "32"
#define LOG_COLOR_BROWN   "33"
#define LOG_COLOR_BLUE    "34"
#define LOG_COLOR_PURPLE  "35"
#define LOG_COLOR_CYAN    "36"
#define LOG_COLOR(COLOR)  "\033[0;" COLOR "m"
#define LOG_BOLD(COLOR)   "\033[1;" COLOR "m"
#define LOG_RESET_COLOR   "\033[0m"

#define LOG_COLOR_DBG     LOG_COLOR(LOG_COLOR_GREEN)
#define LOG_COLOR_WRN     LOG_COLOR(LOG_COLOR_BROWN)
#define LOG_COLOR_ERR     LOG_COLOR(LOG_COLOR_RED)
#define LOG_COLOR_CRT     LOG_BOLD(LOG_COLOR_RED)

#else // CONFIG_DEBUG_LOGS_COLORS

#define LOG_COLOR_DBG     ""
#define LOG_COLOR_WRN     ""
#define LOG_COLOR_ERR     ""
#define LOG_COLOR_CRT     ""
#define LOG_RESET_COLOR   ""

#endif // CONFIG_DEBUG_LOGS_COLORS

#ifdef CONFIG_DEBUG_LOGS

#define DISPLAY_LOG(color, severity, cmp, msg, ...)                                                             \
                      {                                                                                         \
                        portENTER_CRITICAL();                                                                   \
                        printf(color "<" severity ">" "<" cmp ">" "<%-30s(%04i)> " msg "\r\n" LOG_RESET_COLOR,  \
                               __FUNCTION__, __LINE__, ##__VA_ARGS__);                                          \
                        portEXIT_CRITICAL();                                                                    \
                      }

#define DBG_LOG(cmp, msg, ...)  DISPLAY_LOG(LOG_COLOR_DBG, "DBG", cmp, msg, ##__VA_ARGS__)
#define DBG_WRN(cmp, msg, ...)  DISPLAY_LOG(LOG_COLOR_WRN, "WRN", cmp, msg, ##__VA_ARGS__)
#define DBG_ERR(cmp, msg, ...)  DISPLAY_LOG(LOG_COLOR_ERR, "ERR", cmp, msg, ##__VA_ARGS__)
#define DBG_CRT(cmp, msg, ...)  DISPLAY_LOG(LOG_COLOR_CRT, "CRT", cmp, msg, ##__VA_ARGS__)

#else // CONFIG_DEBUG_LOGS

#define DBG_LOG(cmp, ...)
#define DBG_WRN(cmp, ...)
#define DBG_ERR(cmp, ...)
#define DBG_CRT(cmp, ...)

#endif // CONFIG_DEBUG_LOGS

#endif // _LOGS_H_
