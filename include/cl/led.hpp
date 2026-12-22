#pragma once
#include <cstdint>
#include "dl/gpio.hpp"
#include "services/fsm_trace.hpp"

class Led
{
public:
    Led(Gpio &gpio, FsmTrace &trace);

    void set(bool enabled);

private:
    enum class State : uint8_t
    {
        Off,
        On
    };

    Gpio &gpio_;
    FsmTrace &trace_;

    State state_ = State::Off;
};
