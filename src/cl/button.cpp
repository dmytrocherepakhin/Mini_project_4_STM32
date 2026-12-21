#include "cl/button.hpp"
#include "config_app.hpp"

Button::Button(Gpio &gpio, Timer &timer, uint16_t pin, uint32_t timerChannel)
    : gpio_(gpio),
      timer_(timer),
      pin_(pin),
      timer_channel_(timerChannel)
{
}

Button::ButtonEvent Button::onEvent(InputEvent event)
{
    if (event == InputEvent::TimerElapsed)
        timer_.disarm(timer_channel_);

    switch (state_)
    {
    case State::Released:
        if (event == InputEvent::Edge && gpio_.buttonPressed(pin_))
        {
            press_start_us_ = timer_.nowUs();
            state_ = State::DebouncePress;
            timer_.arm(timer_channel_, DEBOUNCE_US);
        }
        break;

    case State::DebouncePress:
        if (event == InputEvent::Edge)
        {
            timer_.arm(timer_channel_, DEBOUNCE_US);
        }
        else if (event == InputEvent::TimerElapsed)
        {
            if (gpio_.buttonPressed(pin_))
            {
                uint32_t elapsed = timer_.nowUs() - press_start_us_;

                if (elapsed >= LONG_PRESS_US)
                {
                    state_ = State::LongPressed;
                }
                else
                {
                    state_ = State::Pressed;
                    timer_.arm(timer_channel_, LONG_PRESS_US - elapsed);
                }
            }
            else
            {
                state_ = State::Released;
            }
        }
        break;

    case State::Pressed:
        if (event == InputEvent::Edge && !gpio_.buttonPressed(pin_))
        {
            uint32_t elapsed = timer_.nowUs() - press_start_us_;

            state_ = elapsed >= LONG_PRESS_US
                         ? State::DebounceReleaseLong
                         : State::DebounceReleaseShort;

            timer_.arm(timer_channel_, DEBOUNCE_US);
        }
        else if (event == InputEvent::TimerElapsed)
        {
            if (gpio_.buttonPressed(pin_))
            {
                state_ = State::LongPressed;
            }
            else
            {
                state_ = State::DebounceReleaseLong;
                timer_.arm(timer_channel_, DEBOUNCE_US);
            }
        }
        break;

    case State::LongPressed:
        if (event == InputEvent::Edge && !gpio_.buttonPressed(pin_))
        {
            state_ = State::DebounceReleaseLong;
            timer_.arm(timer_channel_, DEBOUNCE_US);
        }
        break;

    case State::DebounceReleaseShort:
    case State::DebounceReleaseLong:
        if (event == InputEvent::Edge)
        {
            timer_.arm(timer_channel_, DEBOUNCE_US);
        }
        else if (event == InputEvent::TimerElapsed)
        {
            if (!gpio_.buttonPressed(pin_))
            {
                ButtonEvent result = state_ == State::DebounceReleaseLong
                                         ? ButtonEvent::LongPress
                                         : ButtonEvent::ShortPress;

                state_ = State::Released;
                return result;
            }

            if (state_ == State::DebounceReleaseLong)
            {
                state_ = State::LongPressed;
            }
            else
            {
                uint32_t elapsed = timer_.nowUs() - press_start_us_;

                if (elapsed >= LONG_PRESS_US)
                {
                    state_ = State::LongPressed;
                }
                else
                {
                    state_ = State::Pressed;
                    timer_.arm(timer_channel_, LONG_PRESS_US - elapsed);
                }
            }
        }
        break;
    }

    return ButtonEvent::None;
}
