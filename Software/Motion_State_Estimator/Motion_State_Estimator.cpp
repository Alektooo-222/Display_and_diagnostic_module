#include "Motion_State_Estimator.h"
#include "main.h"

#define V_REF_INT 1200

Steering_Position_Sensor::Steering_Position_Sensor()
{
    v_dd_mV = 0.0;
    current_position_mV = 0.0;
    calib_left_mV = 0;
    calib_right_mV = 0;
    count_of_left = 0;
    count_of_right = -1;
    mutex = UNLOCK;
    previous_position_mV = 1500;
}

Steering_Position_Sensor::~Steering_Position_Sensor()
{
}

void Steering_Position_Sensor::mutex_lock(void)
{
    mutex = LOCK;
}

void Steering_Position_Sensor::mutex_unlock(void)
{
    mutex = UNLOCK;
}

void Steering_Position_Sensor::set_current_position(uint16_t *adc_row)
{
    v_dd_mV = 0.95 * v_dd_mV + 0.05 * static_cast<double>((V_REF_INT * 4095) / adc_row[1]);                     /* 0.9 * v_dd_mV + 0.1 * */
    current_position_mV = 0.95 * current_position_mV + 0.05 * static_cast<double>(adc_row[0] * v_dd_mV) / 4095; /* 0.9 * current_position_mV + 0.1 * */

    if (calib_left_mV < calib_right_mV && calib_done == 1)
    {
        if ( current_position_mV > (calib_left_mV + DELTA_mV) && current_position_mV < (calib_right_mV - DELTA_mV))
        {
            previous_position_mV = 1500;
        }

        if ((current_position_mV < (calib_left_mV + DELTA_mV)) && (previous_position_mV > (calib_left_mV + DELTA_mV)))
        {
            previous_position_mV = calib_left_mV;
            count_of_left++;
        }

        if ((current_position_mV > (calib_right_mV - DELTA_mV)) && (previous_position_mV < (calib_right_mV - DELTA_mV)))
        {
            previous_position_mV = calib_right_mV;
            count_of_right++;
        }
    }

    if (calib_left_mV > calib_right_mV && calib_done == 1)
    {
        if ( current_position_mV < (calib_left_mV - DELTA_mV) && current_position_mV > (calib_right_mV + DELTA_mV))
        {
            previous_position_mV = 1500;
        }

        if ((current_position_mV < (calib_right_mV + DELTA_mV)) && (previous_position_mV > (calib_right_mV + DELTA_mV)))
        {
            previous_position_mV = calib_right_mV;
            count_of_right++;
        }

        if ((current_position_mV > (calib_left_mV - DELTA_mV)) && (previous_position_mV < (calib_left_mV - DELTA_mV)))
        {
            previous_position_mV = calib_left_mV;
            count_of_left++;
        }
    }
}

uint16_t Steering_Position_Sensor::get_v_dd_mV(void)
{
    return v_dd_mV;
}

uint16_t Steering_Position_Sensor::get_current_position_mV(void)
{
    return current_position_mV;
}

uint32_t Steering_Position_Sensor::get_count_of_left(void)
{
    return count_of_left;
}

uint32_t Steering_Position_Sensor::get_count_of_right(void)
{
    return count_of_right;
}

uint8_t Steering_Position_Sensor::get_mutex(void)
{
    return mutex;
}

void Steering_Position_Sensor::set_calib_left_mV(uint16_t v)
{
    calib_left_mV = v;
}

void Steering_Position_Sensor::set_calib_right_mV(uint16_t v)
{
    calib_right_mV = v;
}

uint16_t Steering_Position_Sensor::get_calib_left(void)
{
    return calib_left_mV;
}

uint16_t Steering_Position_Sensor::get_calib_right(void)
{
    return calib_right_mV;
}

/* Differential_Sensor::Differential_Sensor()
{
}

Differential_Sensor::~Differential_Sensor()
{
} */

Differential_Sensor::Differential_Sensor()
{
    previous_freq = 100;
    current_freq = 100;
}

Differential_Sensor::~Differential_Sensor()
{
}

uint16_t Differential_Sensor::get_previous_freq()
{
    return previous_freq;
}

void Differential_Sensor::set_previous_freq(uint16_t v)
{
    previous_freq = v;
}

uint16_t Differential_Sensor::get_current_freq()
{
    return current_freq;
}

void Differential_Sensor::set_current_freq(uint16_t v)
{
    current_freq = v;
}

Steering_Position_Sensor pos_sen = Steering_Position_Sensor();
Differential_Sensor dif_sen_1 = Differential_Sensor();
Differential_Sensor dif_sen_2 = Differential_Sensor();