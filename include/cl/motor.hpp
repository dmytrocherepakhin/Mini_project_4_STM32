#pragma once
#include <cstdint>
#include "dl/pwm.hpp"
#include "dl/timer.hpp"
#include "services/fsm_trace.hpp"

class Motor
{
public:
    Motor(Pwm &pwm, Timer &timer, FsmTrace &trace);

    void setSpeedFromRaw(uint16_t raw);
    void stop();
    uint16_t dutyPermil() const;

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

    FsmTrace &trace_;

    void setState(State state, const char *event);
    static const char *stateName(State state);
};
