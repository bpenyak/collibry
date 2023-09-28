/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f7xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define I2C1_SCL_Pin GPIO_PIN_8
#define I2C1_SCL_GPIO_Port GPIOB
#define SD1_CLK_Pin GPIO_PIN_12
#define SD1_CLK_GPIO_Port GPIOC
#define TCK_SWCLK_Pin GPIO_PIN_14
#define TCK_SWCLK_GPIO_Port GPIOA
#define TMS_SWDIO_Pin GPIO_PIN_13
#define TMS_SWDIO_GPIO_Port GPIOA
#define I2C1_SDA_Pin GPIO_PIN_9
#define I2C1_SDA_GPIO_Port GPIOB
#define QSPI_BK1_NCS_Pin GPIO_PIN_6
#define QSPI_BK1_NCS_GPIO_Port GPIOB
#define DIGITAL_OUTPUT_1_Pin GPIO_PIN_13
#define DIGITAL_OUTPUT_1_GPIO_Port GPIOJ
#define SD_CARD_PRESENT_Pin GPIO_PIN_12
#define SD_CARD_PRESENT_GPIO_Port GPIOJ
#define SD1_D3_Pin GPIO_PIN_11
#define SD1_D3_GPIO_Port GPIOC
#define SD1_D2_Pin GPIO_PIN_10
#define SD1_D2_GPIO_Port GPIOC
#define EXPANDER_INT_Pin GPIO_PIN_8
#define EXPANDER_INT_GPIO_Port GPIOI
#define DIGITAL_OUTPUT_3_Pin GPIO_PIN_6
#define DIGITAL_OUTPUT_3_GPIO_Port GPIOK
#define DIGITAL_INPUT_0_Pin GPIO_PIN_5
#define DIGITAL_INPUT_0_GPIO_Port GPIOK
#define DIGITAL_OUTPUT_2_Pin GPIO_PIN_14
#define DIGITAL_OUTPUT_2_GPIO_Port GPIOJ
#define USER_BTN_Pin GPIO_PIN_13
#define USER_BTN_GPIO_Port GPIOC
#define DIGITAL_INPUT_1_Pin GPIO_PIN_4
#define DIGITAL_INPUT_1_GPIO_Port GPIOK
#define DIGITAL_INPUT_2_Pin GPIO_PIN_3
#define DIGITAL_INPUT_2_GPIO_Port GPIOK
#define DIGITAL_INPUT_3_Pin GPIO_PIN_15
#define DIGITAL_INPUT_3_GPIO_Port GPIOJ
#define SD1_CMD_Pin GPIO_PIN_2
#define SD1_CMD_GPIO_Port GPIOD
#define OSC32_IN_Pin GPIO_PIN_14
#define OSC32_IN_GPIO_Port GPIOC
#define OSC32_OUT_Pin GPIO_PIN_15
#define OSC32_OUT_GPIO_Port GPIOC
#define SD1_D1_Pin GPIO_PIN_9
#define SD1_D1_GPIO_Port GPIOC
#define OSC_IN_Pin GPIO_PIN_0
#define OSC_IN_GPIO_Port GPIOH
#define LED0_Pin GPIO_PIN_15
#define LED0_GPIO_Port GPIOI
#define SD1_D0_Pin GPIO_PIN_8
#define SD1_D0_GPIO_Port GPIOC
#define OSC_OUT_Pin GPIO_PIN_1
#define OSC_OUT_GPIO_Port GPIOH
#define QSPI_BK1_IO2_Pin GPIO_PIN_7
#define QSPI_BK1_IO2_GPIO_Port GPIOF
#define QSPI_BK1_IO3_Pin GPIO_PIN_6
#define QSPI_BK1_IO3_GPIO_Port GPIOF
#define QSPI_BK1_IO1_Pin GPIO_PIN_9
#define QSPI_BK1_IO1_GPIO_Port GPIOF
#define QSPI_BK1_IO0_Pin GPIO_PIN_8
#define QSPI_BK1_IO0_GPIO_Port GPIOF
#define QSPI_CLK_Pin GPIO_PIN_2
#define QSPI_CLK_GPIO_Port GPIOB
#define LTE_DTR_Pin GPIO_PIN_4
#define LTE_DTR_GPIO_Port GPIOJ
#define LTE_GPS_Power_Pin GPIO_PIN_5
#define LTE_GPS_Power_GPIO_Port GPIOJ
#define LED3_Pin GPIO_PIN_3
#define LED3_GPIO_Port GPIOJ
#define DIGITAL_OUTPUT_0_Pin GPIO_PIN_2
#define DIGITAL_OUTPUT_0_GPIO_Port GPIOJ
#define LED1_Pin GPIO_PIN_0
#define LED1_GPIO_Port GPIOJ
#define LED2_Pin GPIO_PIN_1
#define LED2_GPIO_Port GPIOJ

/* USER CODE BEGIN Private defines */
#define CONFIG_DEBUG_LOGS
#define CONFIG_DEBUG_LOGS_COLORS  1

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
