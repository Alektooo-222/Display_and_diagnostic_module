/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
//#include "lvgl.h"
/* #include "Motion_State_Estimator.h"
extern Steering_Position_Sensor pos_sen; */

/* #include "Adafruit_ST7796S_kbv.h" */
#include "swoTrace.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
extern uint8_t adc_ready;
extern uint8_t spi1_ready;
extern uint8_t adc_show;
extern uint8_t freq_show;
extern volatile uint16_t adc[2];
extern double V_dd;
extern uint32_t flags;
extern uint16_t freq1;
extern uint16_t freq2;
extern uint8_t sec_5_diff_1;
extern uint8_t sec_5_diff_2;
extern uint8_t calib_done;
/* extern Adafruit_ST7796S_kbv * tft_p; */
/* extern Adafruit_ST7796S_kbv tft; */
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
#define TPEN_Pin GPIO_PIN_13
#define TPEN_GPIO_Port GPIOC
#define ADC_IN_Pin GPIO_PIN_0
#define ADC_IN_GPIO_Port GPIOC
#define TCS_Pin GPIO_PIN_2
#define TCS_GPIO_Port GPIOC
#define DIS_DC_Pin GPIO_PIN_0
#define DIS_DC_GPIO_Port GPIOB
#define DIS_RES_Pin GPIO_PIN_1
#define DIS_RES_GPIO_Port GPIOB
#define DIS_CS_Pin GPIO_PIN_10
#define DIS_CS_GPIO_Port GPIOB
#define FLASH_CS_Pin GPIO_PIN_4
#define FLASH_CS_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
