#include "cl/button.hpp"
#include "config_app.hpp"

Button::Button(Gpio &gpio, Timer &timer, uint16_t pin,
               uint32_t timerChannel, FsmTrace &trace,
               const char *name)
    : gpio_(gpio),
      timer_(timer),
      pin_(pin),
      timer_channel_(timerChannel),
      trace_(trace),
      name_(name)
{
}

Button::ButtonEvent Button::onEvent(InputEvent event)
{
    const State previous_state = state_;
    ButtonEvent result = ButtonEvent::None;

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
                result = state_ == State::DebounceReleaseLong
                             ? ButtonEvent::LongPress
                             : ButtonEvent::ShortPress;

                state_ = State::Released;
                break;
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

    // Логування переходів FSM та розпізнаних натискань
    if (previous_state != state_)
    {
        const char *event_name =
            event == InputEvent::Edge ? "Edge" : "TimerElapsed";

        if (result == ButtonEvent::ShortPress)
            event_name = "ShortPress";
        else if (result == ButtonEvent::LongPress)
            event_name = "LongPress";

        trace_.push(name_,
                    event_name,
                    stateName(previous_state),
                    stateName(state_));
    }

    return result;
}

// Отримання текстової назви стану FSM
const char *Button::stateName(State state)
{
    switch (state)
    {
    case State::Released:
        return "Released";

    case State::DebouncePress:
        return "DebouncePress";

    case State::Pressed:
        return "Pressed";

    case State::LongPressed:
        return "LongPressed";

    case State::DebounceReleaseShort:
        return "DebounceReleaseShort";

    case State::DebounceReleaseLong:
        return "DebounceReleaseLong";
    }

    return "Unknown";
}
