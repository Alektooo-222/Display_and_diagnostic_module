#ifndef __CALLBACK_H__
#define __CALLBACK_H__

#include "stm32f4xx_hal.h"
/* #include "Adafruit_ST7796S_kbv.h"

extern Adafruit_ST7796S_kbv * tft_p; */

#ifdef __cplusplus
extern "C" {
#endif


/* #include "FreeRTOS.h"
#include "task.h"
#include "spi.h"
#include "semphr.h" */

//#include "display_st7796_port.h"

/* extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3; */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim);
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc);
/* #include "lcd_config.h" */

/* extern SemaphoreHandle_t spi1TxDone;
extern SemaphoreHandle_t spi1Mutex;
extern TaskHandle_t Show_Touch_Task_Handle;
extern uint8_t tp_state;

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *h);
void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *h);
void HAL_SPI_AbortCpltCallback(SPI_HandleTypeDef *h);
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin); */


#ifdef __cplusplus
}
#endif

#endif /* __CALLBACK_H__ */