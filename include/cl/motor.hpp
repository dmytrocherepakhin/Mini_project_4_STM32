#pragma once
#include <cstdint>
#include "dl/pwm.hpp"
#include "dl/timer.hpp"

class Motor
{
public:
    Motor(Pwm &pwm, Timer &timer);

    void setSpeedFromRaw(uint16_t raw); // Обробка ADC та керування PWM двигуна
    void stop();                        // Зупинка двигуна
    uint16_t dutyPermil() const;        // Поточний встановлений PWM

private:
    enum class State : uint8_t
    {
        Stopped,
        Starting,
        Running
    };

    void setDuty(uint16_t duty);

    Pwm &pwm_;
    Timer &timer_;
    State state_ = State::Stopped;
    uint16_t target_duty_ = 0;
    uint16_t duty_permille_ = 0;
    uint32_t start_time_us_ = 0;
};
