/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* #include "swoTrace.h" */

#include <stdint.h>
#include <math.h>
#include <stdlib.h>

#include "dwt.h"
#include "Adafruit_ST7796S_kbv.h"
#include "pic_ad.h"
#include "Touch_xpt2046.h"

#include "Motion_State_Estimator.h"

#ifdef __cplusplus
extern "C"
{
#endif

#include "w25qxx.h"

#ifdef __cplusplus
}
#endif

#define __WHILE__ 1
#define SWO_TRACE 0
#define OFFSET_CALIB_VALUE 4
#define NUMBER_BYTES_CALIB_VALUE 4
#define PAGE_ADDRESS_CALIB_VALUE 0

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LCD_CS_LOW() HAL_GPIO_WritePin(DIS_CS_GPIO_Port, DIS_CS_Pin, GPIO_PIN_RESET)
#define LCD_CS_HIGH() HAL_GPIO_WritePin(DIS_CS_GPIO_Port, DIS_CS_Pin, GPIO_PIN_SET)

#define LCD_DC_LOW() HAL_GPIO_WritePin(DIS_DC_GPIO_Port, DIS_DC_Pin, GPIO_PIN_RESET)
#define LCD_DC_HIGH() HAL_GPIO_WritePin(DIS_DC_GPIO_Port, DIS_DC_Pin, GPIO_PIN_SET)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

uint8_t adc_ready = 0;
uint8_t spi1_ready = 1;
uint8_t adc_show = 0;
uint8_t freq_show = 0;
uint8_t sec_5_diff_1 = 0;
uint8_t sec_5_diff_2 = 0;
uint32_t flags = 0;
volatile uint16_t adc[2];
double V_dd;
uint16_t freq1 = 100;
uint16_t freq2 = 100;
uint8_t calib_done = 0;

uint16_t cur_pos_mV = 0; ////////////////////////////////
uint32_t cur_count_left = 0;
uint32_t cur_count_right = 0;
double cur_pos_percent = 0;

uint8_t need_calib = 0;

Adafruit_ST7796S_kbv tft = Adafruit_ST7796S_kbv();
Touch_xpt2046 tp = Touch_xpt2046(&tft);

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void Calibration();
void Read_calib_value();

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 *

 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI1_Init();
  MX_SPI2_Init();
  MX_TIM1_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_SPI3_Init();
  MX_TIM4_Init();
  MX_TIM5_Init();
  MX_TIM6_Init();

  /* USER CODE BEGIN 2 */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  HAL_TIM_Base_Start_IT(&htim1);
  HAL_TIM_Base_Start(&htim2);
  HAL_TIM_Base_Start(&htim3);
  // HAL_TIM_Base_Start_IT(&htim4);
  HAL_TIM_Base_Start_IT(&htim6);

#if SWO_TRACE
  swoInit(0xFFFFFFFF, SystemCoreClock, SWO_STLINK_V2_MAX_SPEED); // All ITM ports, 72 MHz, 2.25 Mbps (max speed for ST-LINK V2, 8 us per byte)
#endif

#if SWO_TRACE
  LOGI("Count\n"); // %d", tick);  // LOGI is info level
#endif

  dwtInit();

  W25qxx_Init();
  
  // hw_reset
  HAL_GPIO_WritePin(DIS_RES_GPIO_Port, DIS_RES_Pin, GPIO_PIN_RESET);
  HAL_Delay(20);
  HAL_GPIO_WritePin(DIS_RES_GPIO_Port, DIS_RES_Pin, GPIO_PIN_SET);
  HAL_Delay(120);

  char textbuf[50];

  tft.begin();
  tft.setRotation(1);

  tft.clearScreen(ST7796S_WHITE);

  uint32_t tick = 0;

  tft.showString(10, 16, (uint8_t *)"Do you need to calibrait?", ST7796S_BLACK, ST7796S_GREEN, 32, 1);
  tft.showString(100, tft.get_height() - 150 + 60, (uint8_t *)"YES", ST7796S_BLACK, ST7796S_GREEN, 32, 1);
  tft.showString(tft.get_width() - 100, tft.get_height() - 150 + 60, (uint8_t *)"NO", ST7796S_BLACK, ST7796S_GREEN, 32, 1);

  while (1)
  {

    if (tick % 5 == 0)
    {
      if (tp.get_sta() & TP_PRES_DOWN)
      {
        if ((tp.get_x() < (tft.get_width() / 2)) && (tp.get_y() > (tft.get_height() - 150)))
        {
          need_calib = 1;
        }
        else if ((tp.get_x() < (tft.get_width() / 2)) && (tp.get_y() < (tft.get_height() - 150)))
        {
          need_calib = 0;
        }
        break;
      }
    }
    tp.TP_Scan(0);
    tick++;
  }

  if (need_calib)
  {
    Calibration();
  }
  else
  {
    Read_calib_value();
  }

  tft.clearScreen(ST7796S_WHITE);

  sprintf(textbuf, "Frequency 1, Hz:");
  tft.showString(5, 8 + (32 * 0), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  sprintf(textbuf, "State of diff 1:");
  tft.showString(5, 8 + (32 * 1), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  sprintf(textbuf, "Frequency 2, Hz:");
  tft.showString(5, 8 + (32 * 3), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  sprintf(textbuf, "State of diff 2:");
  tft.showString(5, 8 + (32 * 4), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  sprintf(textbuf, "Steering position:");
  tft.showString(5, 8 + (32 * 6), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  sprintf(textbuf, "Count of left:");
  tft.showString(5, 8 + (32 * 7), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  sprintf(textbuf, "Count of right:");
  tft.showString(5, 8 + (32 * 8), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  while (1)
  {
    if (freq_show == 1)
    {

      sprintf(textbuf, "%d   ", freq1);
      tft.showString(5 + (17 * 16), 8 + (32 * 0), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                     32, 0);

      if ((dif_sen_1.get_previous_freq() <= (FREQ_OF_TURN_ON_DIFF - 10) || dif_sen_1.get_previous_freq() >= (FREQ_OF_TURN_ON_DIFF + 10)) && dif_sen_1.get_current_freq() >= (FREQ_OF_TURN_ON_DIFF - 10) && dif_sen_1.get_current_freq() <= (FREQ_OF_TURN_ON_DIFF + 10))
      {
        HAL_TIM_Base_Start_IT(&htim4);
        dif_sen_1.set_previous_freq(FREQ_OF_TURN_ON_DIFF);
      }

      if (dif_sen_1.get_previous_freq() == FREQ_OF_TURN_ON_DIFF && htim4.State == HAL_TIM_STATE_BUSY && !(dif_sen_1.get_current_freq() >= (FREQ_OF_TURN_ON_DIFF - 10) && dif_sen_1.get_current_freq() <= (FREQ_OF_TURN_ON_DIFF + 10)))
      {
        HAL_TIM_Base_Stop_IT(&htim4);
      }

      if ((dif_sen_1.get_previous_freq() <= (FREQ_OF_TURN_OFF_DIFF - 10) || dif_sen_1.get_previous_freq() >= (FREQ_OF_TURN_OFF_DIFF + 10)) && dif_sen_1.get_current_freq() >= (FREQ_OF_TURN_OFF_DIFF - 10) && dif_sen_1.get_current_freq() <= (FREQ_OF_TURN_OFF_DIFF + 10))
      {
        dif_sen_1.set_previous_freq(FREQ_OF_TURN_OFF_DIFF);
        tft.fillRectangle(5 + (17 * 16), 8 + (32 * 1), 11 * 16, 32, ST7796S_WHITE);
        sprintf(textbuf, "OFF");
        tft.showString(5 + (17 * 16), 8 + (32 * 1), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                       32, 0);
      }

      if ((dif_sen_1.get_previous_freq() <= (FREQ_OF_ERROR_DIFF - 10) || dif_sen_1.get_previous_freq() >= (FREQ_OF_ERROR_DIFF + 10)) && dif_sen_1.get_current_freq() >= (FREQ_OF_ERROR_DIFF - 10) && dif_sen_1.get_current_freq() <= (FREQ_OF_ERROR_DIFF + 10))
      {
        dif_sen_1.set_previous_freq(FREQ_OF_ERROR_DIFF);
        tft.fillRectangle(5 + (17 * 16), 8 + (32 * 1), 11 * 16, 32, ST7796S_WHITE);
        sprintf(textbuf, "ERROR");
        tft.showString(5 + (17 * 16), 8 + (32 * 1), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                       32, 0);
      }

      if (!(dif_sen_1.get_current_freq() >= (FREQ_OF_ERROR_DIFF - 10) && dif_sen_1.get_current_freq() <= (FREQ_OF_ERROR_DIFF + 10)) && !(dif_sen_1.get_current_freq() >= (FREQ_OF_TURN_OFF_DIFF - 10) && dif_sen_1.get_current_freq() <= (FREQ_OF_TURN_OFF_DIFF + 10)) && !(dif_sen_1.get_current_freq() >= (FREQ_OF_TURN_ON_DIFF - 10) && dif_sen_1.get_current_freq() <= (FREQ_OF_TURN_ON_DIFF + 10)))
      {
        dif_sen_1.set_previous_freq(dif_sen_1.get_current_freq());
        sprintf(textbuf, "UNKNOWN POS");
        tft.showString(5 + (17 * 16), 8 + (32 * 1), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                       32, 0);
      }

      /////////////////////           freq_2             /////////////////
      sprintf(textbuf, "%d   ", freq2);
      tft.showString(5 + (17 * 16), 8 + (32 * 3), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                     32, 0);

      if ((dif_sen_2.get_previous_freq() <= (FREQ_OF_TURN_ON_DIFF - 10) || dif_sen_2.get_previous_freq() >= (FREQ_OF_TURN_ON_DIFF + 10)) && dif_sen_2.get_current_freq() >= (FREQ_OF_TURN_ON_DIFF - 10) && dif_sen_2.get_current_freq() <= (FREQ_OF_TURN_ON_DIFF + 10))
      {
        HAL_TIM_Base_Start_IT(&htim5);
        dif_sen_2.set_previous_freq(FREQ_OF_TURN_ON_DIFF);
      }

      if (dif_sen_2.get_previous_freq() == FREQ_OF_TURN_ON_DIFF && htim5.State == HAL_TIM_STATE_BUSY && !(dif_sen_2.get_current_freq() >= (FREQ_OF_TURN_ON_DIFF - 10) && dif_sen_2.get_current_freq() <= (FREQ_OF_TURN_ON_DIFF + 10)))
      {
        HAL_TIM_Base_Stop_IT(&htim5);
      }

      if ((dif_sen_2.get_previous_freq() <= (FREQ_OF_TURN_OFF_DIFF - 10) || dif_sen_2.get_previous_freq() >= (FREQ_OF_TURN_OFF_DIFF + 10)) && dif_sen_2.get_current_freq() >= (FREQ_OF_TURN_OFF_DIFF - 10) && dif_sen_2.get_current_freq() <= (FREQ_OF_TURN_OFF_DIFF + 10))
      {
        dif_sen_2.set_previous_freq(FREQ_OF_TURN_OFF_DIFF);
        tft.fillRectangle(5 + (17 * 16), 8 + (32 * 4), 11 * 16, 32, ST7796S_WHITE);
        sprintf(textbuf, "OFF");
        tft.showString(5 + (17 * 16), 8 + (32 * 4), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                       32, 0);
      }

      if ((dif_sen_2.get_previous_freq() <= (FREQ_OF_ERROR_DIFF - 10) || dif_sen_2.get_previous_freq() >= (FREQ_OF_ERROR_DIFF + 10)) && dif_sen_2.get_current_freq() >= (FREQ_OF_ERROR_DIFF - 10) && dif_sen_2.get_current_freq() <= (FREQ_OF_ERROR_DIFF + 10))
      {
        dif_sen_2.set_previous_freq(FREQ_OF_ERROR_DIFF);
        tft.fillRectangle(5 + (17 * 16), 8 + (32 * 4), 11 * 16, 32, ST7796S_WHITE);
        sprintf(textbuf, "ERROR");
        tft.showString(5 + (17 * 16), 8 + (32 * 4), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                       32, 0);
      }

      if (!(dif_sen_2.get_current_freq() >= (FREQ_OF_ERROR_DIFF - 10) && dif_sen_2.get_current_freq() <= (FREQ_OF_ERROR_DIFF + 10)) && !(dif_sen_2.get_current_freq() >= (FREQ_OF_TURN_OFF_DIFF - 10) && dif_sen_2.get_current_freq() <= (FREQ_OF_TURN_OFF_DIFF + 10)) && !(dif_sen_2.get_current_freq() >= (FREQ_OF_TURN_ON_DIFF - 10) && dif_sen_2.get_current_freq() <= (FREQ_OF_TURN_ON_DIFF + 10)))
      {
        dif_sen_2.set_previous_freq(dif_sen_2.get_current_freq());
        sprintf(textbuf, "UNKNOWN POS");
        tft.showString(5 + (17 * 16), 8 + (32 * 4), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                       32, 0);
      }

      if (sec_5_diff_1 == 1)
      {
        sec_5_diff_1 = 0;
        tft.fillRectangle(5 + (17 * 16), 8 + (32 * 1), 11 * 16, 32, ST7796S_WHITE);
        sprintf(textbuf, "ON");
        tft.showString(5 + (17 * 16), 8 + (32 * 1), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                       32, 0);
      }

      if (sec_5_diff_2 == 1)
      {
        sec_5_diff_2 = 0;
        tft.fillRectangle(5 + (17 * 16), 8 + (32 * 4), 11 * 16, 32, ST7796S_WHITE);
        sprintf(textbuf, "ON");
        tft.showString(5 + (17 * 16), 8 + (32 * 4), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                       32, 0);
      }

      freq_show = 0;

#if __WHILE__
      if (pos_sen.get_mutex() == UNLOCK)
      {

        pos_sen.mutex_lock();
        cur_pos_mV = pos_sen.get_current_position_mV();
        cur_count_left = pos_sen.get_count_of_left();
        cur_count_right = pos_sen.get_count_of_right();
        pos_sen.mutex_unlock();

        uint16_t wight = abs(pos_sen.get_calib_left() - pos_sen.get_calib_right());
        uint16_t cur_pos_mV_temp;

        if (pos_sen.get_calib_left() > pos_sen.get_calib_right())
        {
          cur_pos_mV_temp = cur_pos_mV - pos_sen.get_calib_right();
        }
        else
        {
          cur_pos_mV_temp = cur_pos_mV - pos_sen.get_calib_left();
        }

        cur_pos_percent = (static_cast<double>(cur_pos_mV_temp) / static_cast<double>(wight)) * 100.0;

        auto integer_part_of_number = static_cast<uint8_t>(cur_pos_percent);
        auto fractional_part_of_number = static_cast<uint8_t>((cur_pos_percent - integer_part_of_number) * 100);

        if (integer_part_of_number >= 100 && fractional_part_of_number > 0)
        {
          integer_part_of_number = 100;
          fractional_part_of_number = 0;
        }

        sprintf(textbuf, "%.2d.%.2d  ", integer_part_of_number, fractional_part_of_number);
        tft.showString(5 + (17 * 18), 8 + (32 * 6), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE, 32, 0);

        sprintf(textbuf, "%lu ", cur_count_left);
        tft.showString(5 + (17 * 18), 8 + (32 * 7), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE, 32, 0);

        sprintf(textbuf, "%lu ", cur_count_right);
        tft.showString(5 + (17 * 18), 8 + (32 * 8), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE, 32, 0);
      }
      freq_show = 0;

#if SWO_TRACE
      dwtReset();
      count_tic_1 = dwtGet();
      LOGI("C"); // %d", tick);  // LOGI is info level
      count_tic_2 = dwtGet();
#endif

      HAL_TIM_Base_Start_IT(&htim1);
    }

#endif
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}


/* USER CODE BEGIN 4 */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {};

  /** Configure the main internal regulator output voltage
   */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Activate the Over-Drive mode
   */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

void Calibration()
{
  uint8_t cnt = 0;

  while (cnt != 100)
  {
    tp.TP_Scan(0);
    HAL_Delay(1);
    cnt++;
  }

  HAL_TIM_Base_Start_IT(&htim6);

  char textbuf[50];

  tft.clearScreen(ST7796S_WHITE);

  uint32_t tick = 0;

  tft.showString(10, 8, (uint8_t *)"Turn the steering wheel to", ST7796S_BLACK, ST7796S_GREEN, 32, 1);
  tft.showString(10, 8 + (32 * 1), (uint8_t *)"the left", ST7796S_BLACK, ST7796S_GREEN, 32, 1);
  // tft.fillRectangle(0, tft.get_height() - 150, tft.get_width() / 2, 150, ST7796S_GREEN);
  tft.showString(70, tft.get_height() - 150 + 60, (uint8_t *)"RECORD", ST7796S_BLACK, ST7796S_GREEN, 32, 1);

  sprintf(textbuf, "Current position:");
  tft.showString(10, 8 + (32 * 2), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  while (1)
  {
    if (tick % 10000 && pos_sen.get_mutex() == UNLOCK && adc_ready == 1) // adc_ready == 1 &&
    {
      pos_sen.mutex_lock();
      cur_pos_mV = pos_sen.get_current_position_mV();
      pos_sen.mutex_unlock();

      sprintf(textbuf, "%d    ", cur_pos_mV);
      tft.showString(10 + (16 * 18), 8 + (32 * 2), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                     32, 0);
      adc_ready = 0;
      HAL_TIM_Base_Start_IT(&htim6);
    }

    if (tick % 5 == 0)
    {
      if (tp.get_sta() & TP_PRES_DOWN)
      {
        if ((tp.get_x() < (tft.get_width() / 2)) && (tp.get_y() > (tft.get_height() - 150)))
        {
          pos_sen.set_calib_left_mV(cur_pos_mV);
        }
        break;
      }
    }
    tp.TP_Scan(0);
    tick++;
  }

  adc_ready = 0;

  tft.showString(10, 8 + (32 * 1), (uint8_t *)"the right", ST7796S_BLACK, ST7796S_WHITE, 32, 0);
  HAL_Delay(500);

  HAL_TIM_Base_Start_IT(&htim6);

  while (1)
  {
    tp.TP_Scan(0);
    tick++;

    if (tick % 10000 && pos_sen.get_mutex() == UNLOCK && adc_ready == 1)
    {
      pos_sen.mutex_lock();
      cur_pos_mV = pos_sen.get_current_position_mV();
      pos_sen.mutex_unlock();
      sprintf(textbuf, "%d    ", cur_pos_mV);
      tft.showString(10 + (16 * 18), 8 + (32 * 2), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                     32, 0);

      adc_ready = 0;
      HAL_TIM_Base_Start_IT(&htim6);
    }

    if (tick % 5 == 0)
    {
      if (tp.get_sta() & TP_PRES_DOWN)
      {
        if ((tp.get_x() < (tft.get_width() / 2)) && (tp.get_y() > (tft.get_height() - 150)))
          pos_sen.set_calib_right_mV(cur_pos_mV);
        break;
      }
    }
  }

  tft.clearScreen(ST7796S_WHITE);

  sprintf(textbuf, "Calib left: %d mV", pos_sen.get_calib_left());
  tft.showString(10, 8 + (32 * 0), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  sprintf(textbuf, "Calib right: %d mV", pos_sen.get_calib_right());
  tft.showString(10, 8 + (32 * 1), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  calib_done = 1;
  HAL_TIM_Base_Stop_IT(&htim6);
  HAL_TIM_Base_Start_IT(&htim6);
  
  HAL_Delay(3000);

  uint8_t buf[NUMBER_BYTES_CALIB_VALUE] = {
      0,
  };

  buf[0] = static_cast<uint8_t>(pos_sen.get_calib_left() >> 8);
  buf[1] = static_cast<uint8_t>(pos_sen.get_calib_left() & 0xFF);
  buf[2] = static_cast<uint8_t>(pos_sen.get_calib_right() >> 8);
  buf[3] = static_cast<uint8_t>(pos_sen.get_calib_right() & 0xFF);

  W25qxx_EraseSector(0);
  W25qxx_WritePage(buf, 0, OFFSET_CALIB_VALUE, NUMBER_BYTES_CALIB_VALUE);
}

void Read_calib_value()
{
  calib_done = 1;
  HAL_TIM_Base_Stop_IT(&htim6);
  HAL_TIM_Base_Start_IT(&htim6);
  
  tft.clearScreen(ST7796S_WHITE);

  char textbuf[50];
  uint8_t buf[NUMBER_BYTES_CALIB_VALUE] = {0,};

  W25qxx_ReadPage(buf, PAGE_ADDRESS_CALIB_VALUE, OFFSET_CALIB_VALUE, NUMBER_BYTES_CALIB_VALUE);

  uint16_t calib_value = 0;
  calib_value |= buf[0] << 8;
  calib_value |= buf[1];
  pos_sen.set_calib_left_mV(calib_value);

  calib_value = 0;
  calib_value |= buf[2] << 8;
  calib_value |= buf[3];
  pos_sen.set_calib_right_mV(calib_value);

  sprintf(textbuf, "Calib left: %d mV", pos_sen.get_calib_left());
  tft.showString(10, 8 + (32 * 0), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  sprintf(textbuf, "Calib right: %d mV", pos_sen.get_calib_right());
  tft.showString(10, 8 + (32 * 1), (uint8_t *)textbuf, ST7796S_BLACK, ST7796S_WHITE,
                 32, 0);

  pos_sen.count_of_right++;
  HAL_Delay(3000);
}
/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
