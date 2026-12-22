#include "cl/led.hpp"

Led::Led(Gpio &gpio, FsmTrace &trace)
    : gpio_(gpio),
      trace_(trace)
{
}

void Led::set(bool enabled)
{
    switch (state_)
    {
    case State::Off:
        if (enabled)
        {
            gpio_.setHeadlights(true);
            state_ = State::On;

            trace_.push("LED", "TurnOn", "OFF", "ON");
        }
        break;

    case State::On:
        if (!enabled)
        {
            gpio_.setHeadlights(false);
            state_ = State::Off;

            trace_.push("LED", "TurnOff", "ON", "OFF");
        }
        break;
    }
}
