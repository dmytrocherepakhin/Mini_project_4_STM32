
#pragma once
#include "stm32f4xx_hal.h"
#include <cstdint>

class Pwm
{
public:
    bool init();
    void setServoPulseUs(uint16_t pulseUs);
    void setMotorDutyPermil(uint16_t dutyPermil);

private:
    TIM_HandleTypeDef handle_servo_tim_ = {};
    TIM_HandleTypeDef handle_motor_tim_ = {};
};
