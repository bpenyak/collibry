/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    rtc.c
  * @brief   This file provides code for the configuration
  *          of the RTC instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "rtc.h"

/* USER CODE BEGIN 0 */
#include <string.h>
#include "semphr.h"

static void update_datetime(void);
void rtc_datetime_update_clbck(void *argument);

SemaphoreHandle_t xTimeSemaphore;
static rtc_datetime_t rtc_datetime = {0};

/* Definitions for datetime_update_sw_timer */
osTimerId_t datetime_update_sw_timerHandle;
const osTimerAttr_t datetime_update_sw_timer_attributes = {
  .name = "datetime_update_sw_timer"
};


/* USER CODE END 0 */

RTC_HandleTypeDef hrtc;

/* RTC init function */
void MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */
  xTimeSemaphore = xSemaphoreCreateMutex();
  if( xTimeSemaphore == NULL ) 
  {
    //Mutex not created
    return;
  }
  /* USER CODE END RTC_Init 0 */

  RTC_TimeTypeDef sTime = {0};
  RTC_DateTypeDef sDate = {0};

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */

  /** Initialize RTC Only
  */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv = 127;
  hrtc.Init.SynchPrediv = 255;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    //Error_Handler();
  }

  /* USER CODE BEGIN Check_RTC_BKUP */
  
  /* creation of datetime_update_sw_timer */
  datetime_update_sw_timerHandle = osTimerNew(rtc_datetime_update_clbck, osTimerPeriodic, NULL, &datetime_update_sw_timer_attributes);
  osTimerStart(datetime_update_sw_timerHandle, DATETIME_UPDATE_DELAY_MS);

  if(HAL_RTCEx_BKUPRead(&hrtc, RTC_INIT_REG) == RTC_IS_INIT_VAL) 
  {
    return;
  }
  /* USER CODE END Check_RTC_BKUP */

  /** Initialize RTC and set the Time and Date
  */
  sTime.Hours = 0x0;
  sTime.Minutes = 0x0;
  sTime.Seconds = 0x0;
  sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
  sTime.StoreOperation = RTC_STOREOPERATION_RESET;
  if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }
  sDate.WeekDay = RTC_WEEKDAY_TUESDAY;
  sDate.Month = RTC_MONTH_MAY;
  sDate.Date = 0x9;
  sDate.Year = 0x23;

  if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK)
  {
    //Error_Handler();
  }
  /* USER CODE BEGIN RTC_Init 2 */
  HAL_RTCEx_BKUPWrite(&hrtc, RTC_INIT_REG, RTC_IS_INIT_VAL);

  /* USER CODE END RTC_Init 2 */
}

void HAL_RTC_MspInit(RTC_HandleTypeDef* rtcHandle)
{

  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};
  if(rtcHandle->Instance==RTC)
  {
  /* USER CODE BEGIN RTC_MspInit 0 */

  /* USER CODE END RTC_MspInit 0 */

  /** Initializes the peripherals clock
  */
    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_RTC;
    PeriphClkInitStruct.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
      Error_Handler();
    }

    /* RTC clock enable */
    __HAL_RCC_RTC_ENABLE();
  /* USER CODE BEGIN RTC_MspInit 1 */

  /* USER CODE END RTC_MspInit 1 */
  }
}

void HAL_RTC_MspDeInit(RTC_HandleTypeDef* rtcHandle)
{

  if(rtcHandle->Instance==RTC)
  {
  /* USER CODE BEGIN RTC_MspDeInit 0 */

  /* USER CODE END RTC_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_RTC_DISABLE();
  /* USER CODE BEGIN RTC_MspDeInit 1 */

  /* USER CODE END RTC_MspDeInit 1 */
  }

  vSemaphoreDelete(xTimeSemaphore);
}

/* USER CODE BEGIN 1 */
/* rtc_datetime_update_clbck function */

static void update_datetime(void)
{
  BaseType_t xHigherPriorityTaskWoken;

  if (xPortIsInsideInterrupt())
  {
    if( xSemaphoreTakeFromISR( xTimeSemaphore, &xHigherPriorityTaskWoken) == pdTRUE ) 
    {
      HAL_RTC_GetTime(&hrtc, &rtc_datetime.time, RTC_FORMAT_BIN);
      HAL_RTC_GetDate(&hrtc, &rtc_datetime.date, RTC_FORMAT_BIN);
      xSemaphoreGiveFromISR( xTimeSemaphore, &xHigherPriorityTaskWoken );
    }
  }
  else
  {
    if( xSemaphoreTake( xTimeSemaphore, 100) == pdTRUE ) 
    {
      HAL_RTC_GetTime(&hrtc, &rtc_datetime.time, RTC_FORMAT_BIN);
      HAL_RTC_GetDate(&hrtc, &rtc_datetime.date, RTC_FORMAT_BIN);
      xSemaphoreGive( xTimeSemaphore);
    }
  }
}

void rtc_datetime_update_clbck(void *argument)
{
  update_datetime();
}

RV_t rtc_update_datetime(RTC_TimeTypeDef *time, RTC_DateTypeDef *date)
{
  RV_t status = RV_SUCCESS;

  status |= HAL_RTC_SetTime(&hrtc, time, RTC_FORMAT_BIN);
  status |= HAL_RTC_SetDate(&hrtc, date, RTC_FORMAT_BIN); 

  return status;
}

void get_datetime(rtc_datetime_t *datetime)
{
  BaseType_t xHigherPriorityTaskWoken;

  if (xPortIsInsideInterrupt())
  {
    if( xSemaphoreTakeFromISR( xTimeSemaphore, &xHigherPriorityTaskWoken) == pdTRUE ) 
    {
      memcpy(&datetime->time, &rtc_datetime.time, sizeof(RTC_TimeTypeDef));
      memcpy(&datetime->date, &rtc_datetime.date, sizeof(RTC_DateTypeDef));
      xSemaphoreGiveFromISR( xTimeSemaphore, &xHigherPriorityTaskWoken );
    }
  }
  else
  {
    if( xSemaphoreTake( xTimeSemaphore, 100) == pdTRUE ) 
    {
      memcpy(&datetime->time, &rtc_datetime.time, sizeof(RTC_TimeTypeDef));
      memcpy(&datetime->date, &rtc_datetime.date, sizeof(RTC_DateTypeDef));
      xSemaphoreGive( xTimeSemaphore);
    }
  }
}

bool date_time_validator(rtc_datetime_t *datetime)
{
  bool state = true;

  if ((datetime->time.Hours < 0) || (datetime->time.Hours > 23))
  {
    state = false;

  }
  
  if ((datetime->time.Minutes < 0) || (datetime->time.Minutes > 59))
  {
    state = false;
  }

  if ((datetime->time.Seconds < 0) || (datetime->time.Seconds > 59))
  {
    state = false;

  }

  if ((datetime->date.WeekDay < 0) || (datetime->date.WeekDay > 7))
  {
    state = false;
  }

  if ((datetime->date.Date < 1) || (datetime->date.Date > 31))
  {
    state = false;

  }

  if ((datetime->date.Year < 0) || (datetime->date.Year > 99) )
  {
    state = false;
  }

  return state;
}


// Convert Date/Time structures to epoch time
uint64_t RTC_ToEpoch(RTC_TimeTypeDef *time, RTC_DateTypeDef *date) {
	uint8_t  a;
	uint16_t y;
	uint8_t  m;
	uint64_t JDN;

	// These hardcore math's are taken from http://en.wikipedia.org/wiki/Julian_day

	// Calculate some coefficients
	a = (14 - date->Month) / 12;
	y = (date->Year + 2000) + 4800 - a; // years since 1 March, 4801 BC
	m = date->Month + (12 * a) - 3; // since 1 March, 4801 BC

	// Gregorian calendar date compute
    JDN  = date->Date;
    JDN += (153 * m + 2) / 5;
    JDN += 365 * y;
    JDN += y / 4;
    JDN += -y / 100;
    JDN += y / 400;
    JDN  = JDN - 32045;
    JDN  = JDN - JULIAN_DATE_BASE;    // Calculate from base date
    JDN *= 86400;                     // Days to seconds
    JDN += time->Hours * 3600;    // ... and today seconds
    JDN += time->Minutes * 60;
    JDN += time->Seconds;

	return JDN;
}

// Convert epoch time to Date/Time structures
void RTC_FromEpoch(uint32_t epoch, RTC_TimeTypeDef *time, RTC_DateTypeDef *date) {
	uint32_t tm;
	uint32_t t1;
	uint32_t a;
	uint32_t b;
	uint32_t c;
	uint32_t d;
	uint32_t e;
	uint32_t m;
	int16_t  year  = 0;
	int16_t  month = 0;
	int16_t  dow   = 0;
	int16_t  mday  = 0;
	int16_t  hour  = 0;
	int16_t  min   = 0;
	int16_t  sec   = 0;
	uint64_t JD    = 0;
	uint64_t JDN   = 0;

	// These hardcore math's are taken from http://en.wikipedia.org/wiki/Julian_day

	JD  = ((epoch + 43200) / (86400 >>1 )) + (2440587 << 1) + 1;
	JDN = JD >> 1;

    tm = epoch; t1 = tm / 60; sec  = tm - (t1 * 60);
    tm = t1;    t1 = tm / 60; min  = tm - (t1 * 60);
    tm = t1;    t1 = tm / 24; hour = tm - (t1 * 24);

    dow   = JDN % 7;
    a     = JDN + 32044;
    b     = ((4 * a) + 3) / 146097;
    c     = a - ((146097 * b) / 4);
    d     = ((4 * c) + 3) / 1461;
    e     = c - ((1461 * d) / 4);
    m     = ((5 * e) + 2) / 153;
    mday  = e - (((153 * m) + 2) / 5) + 1;
    month = m + 3 - (12 * (m / 10));
    year  = (100 * b) + d - 4800 + (m / 10);

    date->Year    = year - 2000;
    date->Month   = month;
    date->Date    = mday;
    // increment by 1 to meet ST driver enumeration
    date->WeekDay = dow + 1;
    time->Hours   = hour;
    time->Minutes = min;
    time->Seconds = sec;
}

uint64_t RTC_GetEpochTime(void)
{
    rtc_datetime_t datetime;
    uint64_t epoch = 0;

    static uint64_t catch_epoch = 0;


    get_datetime(&datetime);

    if (true == date_time_validator(&datetime))
    {
      epoch = RTC_ToEpoch(&datetime.time, &datetime.date);

      // test code
      if ((catch_epoch + 25) < epoch)
      {
        bool catch = true;
      }
      catch_epoch = epoch;
      // end test code
    }
    return epoch;
}

/* USER CODE END 1 */
