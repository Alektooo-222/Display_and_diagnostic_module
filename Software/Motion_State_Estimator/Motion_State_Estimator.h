#ifndef _MOTION_STATE_ESTIMATOR_H_
#define _MOTION_STATE_ESTIMATOR_H_

#include <cstddef>
#include <cstdint>

#define FREQ_OF_TURN_ON_DIFF 150
#define FREQ_OF_TURN_OFF_DIFF 250
#define FREQ_OF_ERROR_DIFF 350
#define DELTA_mV 200

enum MX
{
    LOCK,
    UNLOCK
};

class Steering_Position_Sensor
{
private:
    uint16_t v_dd_mV;
    uint16_t current_position_mV;
    uint16_t previous_position_mV;
    uint16_t calib_left_mV;
    uint16_t calib_right_mV;
    uint32_t count_of_left;
    uint32_t count_of_right;
    uint8_t mutex;
public:
    friend void Read_calib_value();
    Steering_Position_Sensor();
    ~Steering_Position_Sensor();

    void set_current_position(uint16_t *);
    uint16_t get_current_position_mV(void);
    uint16_t get_calib_left(void);
    uint16_t get_calib_right(void);
    uint32_t get_count_of_left(void);
    uint32_t get_count_of_right(void);
    uint16_t get_v_dd_mV(void);
    void mutex_lock(void);
    void mutex_unlock(void);
    uint8_t get_mutex(void);
    /* void position_sensor_handler(uint16_t);
    void calibration(void); */
    void set_calib_left_mV(uint16_t);
    void set_calib_right_mV(uint16_t);
};

class Differential_Sensor
{
private:
    uint16_t previous_freq;
    uint16_t current_freq;
public:
    Differential_Sensor();
    ~Differential_Sensor();
    uint16_t get_previous_freq();
    void set_previous_freq(uint16_t);
    uint16_t get_current_freq();
    void set_current_freq(uint16_t);
};

extern Steering_Position_Sensor pos_sen;
extern Differential_Sensor dif_sen_1;
extern Differential_Sensor dif_sen_2;
#endif