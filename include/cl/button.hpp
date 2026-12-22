#pragma once
#include <cstdint>
#include "dl/gpio.hpp"
#include "dl/timer.hpp"
#include "services/fsm_trace.hpp"

class Button
{
public:
    enum class InputEvent : uint8_t
    {
        Edge,        // Зміна рівня GPIO (EXTI)
        TimerElapsed // Спрацювання каналу порівняння TIM5 (завершення інтервалу)
    };

    enum class ButtonEvent : uint8_t
    {
        None,
        ShortPress,
        LongPress
    };

    Button(Gpio &gpio, Timer &timer, uint16_t pin,
           uint32_t timerChannel, FsmTrace &trace,
           const char *name);

    ButtonEvent onEvent(InputEvent event);

private:
    enum class State : uint8_t
    {
        Released,
        DebouncePress,
        Pressed,
        LongPressed,
        DebounceReleaseShort,
        DebounceReleaseLong
    };

    Gpio &gpio_;
    Timer &timer_;
    uint16_t pin_;
    uint32_t timer_channel_;
    State state_ = State::Released;
    uint32_t press_start_us_ = 0U;

    FsmTrace &trace_;
    const char *name_;

    static const char *stateName(State state);
};
