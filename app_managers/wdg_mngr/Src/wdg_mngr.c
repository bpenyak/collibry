/**
 * @file        wdg_mngr.c
 * @brief       System watchdog implementation
 *
 * @copyright   Copyright (c) 2025 Lemberg Solutions. All Rights Reserved.
 * @author      Ruslan Diachenko ruslan.diachenko@lembergsolutions.com
 */

/* Included Files */

#include <stdbool.h>
#include "wdg_mngr.h"
#include "main.h"
#include "device_cfg.h"
#include "logs.h"

/* Private Pre-Processor Definitions */

#define WDG_MNGR "IWDG"

/* Private Variables */

static IWDG_HandleTypeDef hal_wdg_handle;
static bool wdg_sys_tasks_flags[WDG_SYS_TASK_MAX];

/* Public Functions */

void wdg_init(void)
{
#if USING_IWDT
    /* Reload = (Time(ms)*32000 / (4*2^PR*1000))-1.
     * Set reload period to 30 seconds. */
    hal_wdg_handle.Instance = IWDG;
    hal_wdg_handle.Init.Prescaler = IWDG_PRESCALER_256;
    hal_wdg_handle.Init.Window = IWDG_WINDOW_DISABLE;
    hal_wdg_handle.Init.Reload = 3750;

    if (HAL_IWDG_Init(&hal_wdg_handle) != HAL_OK) {
        DBG_CRT(WDG_MNGR, "Failed to initialize HW watchdog");
    }
#endif
}

void wdg_feed(wdg_sys_task_t task)
{
#if USING_IWDT
    if (task >= WDG_SYS_TASK_MAX)
    {
        return;
    }

    wdg_sys_tasks_flags[task] = true;

    for (wdg_sys_task_t i = WDG_SYS_TASK_DEFAULT; i < WDG_SYS_TASK_MAX; i++)
    {
        if (wdg_sys_tasks_flags[i] == false)
        {
            return;
        }
    }

    memset(wdg_sys_tasks_flags, 0, sizeof(wdg_sys_tasks_flags));

    HAL_IWDG_Refresh(&hal_wdg_handle);
#endif
}
