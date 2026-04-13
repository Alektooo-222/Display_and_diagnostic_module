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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdint.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

typedef struct {
    uint16_t psc;
    uint32_t arr;
    uint32_t ccr;     // если PWM не нужен — можно игнорировать
    uint32_t f_real;  // фактическая частота, Гц
} tim_cfg_t;

static uint32_t u32_abs_diff(uint32_t a, uint32_t b) {
    return (a > b) ? (a - b) : (b - a);
}

tim_cfg_t tim_pick(uint32_t f_tim, uint32_t f_hz, uint8_t arr_bits, float duty)
{
    tim_cfg_t best = {0};
    uint32_t arr_max = (arr_bits == 32) ? 0xFFFFFFFFu : 0xFFFFu;

    // защита от деления на 0
    if (f_hz == 0 || f_tim == 0) {
        best.psc = 0;
        best.arr = 0;
        best.ccr = 0;
        best.f_real = 0;
        return best;
    }

    uint32_t best_err = 0xFFFFFFFFu;

    for (uint32_t psc = 0; psc <= 0xFFFFu; psc++) {
        // вычисляем ARR примерно как round(f_tim/((psc+1)*f_hz) - 1)
        // используем целочисленное округление:
        uint64_t denom = (uint64_t)(psc + 1) * (uint64_t)f_hz;
        uint64_t q = (uint64_t)f_tim;

        if (denom == 0) continue;

        // значение (ARR+1) ≈ round(f_tim/denom)
        uint64_t arrp1 = (q + denom/2) / denom; // round()

        if (arrp1 == 0) continue;       // ARR был бы -1
        if (arrp1 > (uint64_t)(arr_max + 1u)) continue;

        uint32_t arr = (uint32_t)(arrp1 - 1u);

        // фактическая частота
        uint32_t f_real = (uint32_t)((uint64_t)f_tim / ((uint64_t)(psc + 1u) * (uint64_t)(arr + 1u)));

        uint32_t err = u32_abs_diff(f_real, f_hz);
        if (err < best_err) {
            best_err = err;
            best.psc = (uint16_t)psc;
            best.arr = arr;
            best.f_real = f_real;

            // CCR по duty (0..1)
            if (duty < 0.0f) duty = 0.0f;
            if (duty > 1.0f) duty = 1.0f;

            uint32_t ccr = (uint32_t)((duty * (float)(arr + 1u)) + 0.5f); // round
            if (ccr > arr) ccr = arr;
            best.ccr = ccr;

            if (best_err == 0) break; // идеальное попадание
        }
    }

    return best;
}

uint32_t frec1 = 250;
uint32_t frec2 = 250;
tim_cfg_t tm1;
tim_cfg_t tm2;

/* USER CODE END 0 */

/**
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
  MX_TIM1_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_Delay(100);
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_4);
  while (1)
  {
    tm1 = tim_pick(64000000, frec1, 16, 0.5);
    TIM1->ARR = tm1.arr;
    TIM1->PSC = tm1.psc;
    TIM1->CCR1 = tm1.ccr;

    tm2 = tim_pick(64000000, frec2, 16, 0.5);
    TIM2->ARR = tm2.arr;
    TIM2->PSC = tm2.psc;
    TIM2->CCR4 = tm2.ccr;
    /* USER CODE END WHILE */
    GPIO_BSRR_BS2;
    GPIO_BSRR_BR2;
    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV2;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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

#ifdef  USE_FULL_ASSERT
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
