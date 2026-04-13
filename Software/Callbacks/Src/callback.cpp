#include "callback.h"

#include "main.h"
#include "swoTrace.h"
#include "tim.h"
#include "spi.h"
#include "adc.h"

#include "Motion_State_Estimator.h"

#define V_REF_INT 1.2

char textbuf[50];

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == &htim1)
    {
        HAL_StatusTypeDef st1 = HAL_TIM_Base_Stop_IT(&htim1);
        /* uint16_t count_main = __HAL_TIM_GET_COUNTER(&htim2);        // значение в счётчике таймера №2
        uint16_t count_secondary = __HAL_TIM_GET_COUNTER(&htim3);   // значение в счётчике таймера №3
        uint16_t arr = __HAL_TIM_GET_AUTORELOAD(&htim2);            // значение переполнения таймера №2 (65535)
        uint32_t freq = count_main + (count_secondary * (arr + 1)); // вычисляем */

        // uint32_t freq = TIM2->CNT + (TIM3->CNT << 16); // это вариант на регистрах, предыдущие четыре строчки можно закомментить

        ///////////////////////// Вывод информации ///////////////////////////////
        /* char str[96] = {
            0,
        }; */

        // snprintf(str, 96, "FREQUENCY: %.3f MHz | %.3f KHz | %lu Hz\n--------------------\n", (float)freq / 1000000.0, (float)freq / 1000.0, freq);
        // HAL_UART_Transmit(&huart1, (uint8_t *)str, strlen(str), 1000);

        freq1 = TIM3->CNT;
        freq2 = TIM2->CNT;

        dif_sen_1.set_current_freq(TIM3->CNT);
        dif_sen_2.set_current_freq(TIM2->CNT);

        /* TIM2->CNT = 0;
        TIM3->CNT = 0; */

        // LOGI("Freq_1: %d, Freq_2: %d\r\n", freq1, freq2);

        /* HAL_TIM_Base_Stop_IT(&htim1); */

        //////////////// Обнуляем счётчики и рестартуем таймер №1 /////////////////
        __HAL_TIM_SET_COUNTER(&htim2, 0x0000);
        __HAL_TIM_SET_COUNTER(&htim3, 0x0000);
        /* HAL_TIM_Base_Start_IT(&htim1); */

        freq_show = 1;

        // HAL_TIM_Base_Stop_IT(&htim4);

        /* adc_ready = 0; */
        /* HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc, 2); */
    }

    /* if (htim == &htim4)
    {
        HAL_TIM_Base_Stop_IT(&htim4); */

        /* adc_ready = 0; */
        /* HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc, 2);
    } */

    if (htim == &htim4)
    {
        HAL_TIM_Base_Stop_IT(&htim4);
        sec_5_diff_1 = 1;
    }

    if (htim == &htim5)
    {
        HAL_TIM_Base_Stop_IT(&htim5);
        sec_5_diff_2 = 1;
    }

    if (htim == &htim6)
    {
        HAL_TIM_Base_Stop_IT(&htim6);
        HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc, 2);
    }
    
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
    if (hspi == &hspi1)
    {
        spi1_ready = 1;
    }
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) // check if the interrupt comes from ACD1
    {
        // adc = HAL_ADC_GetValue(&hadc1);
        /* V_dd = static_cast<double>((V_REF_INT         // V_Sense = (float)(adc[1] * V_dd) / 4095.0;
* 4095.0) / adc[1]); */

        adc_ready = 1;

        if (pos_sen.get_mutex() == UNLOCK)
        {
            pos_sen.mutex_lock();
            pos_sen.set_current_position((uint16_t *)(adc));
            pos_sen.mutex_unlock();
        }

        //HAL_TIM_Base_Start_IT(&htim4);

        adc_show = 1;
        if (calib_done)
        {
            HAL_TIM_Base_Start_IT(&htim6);
        }
    }
}