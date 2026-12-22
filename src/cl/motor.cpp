#include "cl/motor.hpp"
#include "config_app.hpp"

Motor::Motor(Pwm &pwm, Timer &timer, FsmTrace &trace)
    : pwm_(pwm),
      timer_(timer),
      trace_(trace)
{
}

void Motor::setSpeedFromRaw(uint16_t raw)
{
    // Перетворення значення ADC на коефіцієнт заповнення PWM
    target_duty_ = raw * 1000U / ADC_MAX;

    // Зупинка при значенні нижче мінімального робочого PWM
    if (target_duty_ == 0U || target_duty_ < MOTOR_MIN_PERMIL)
    {
        if (state_ != State::Stopped)
            stop();

        return;
    }

    switch (state_)
    {
    case State::Stopped:
        // Запуск із підвищеним PWM за необхідності
        if (target_duty_ < MOTOR_START_PERMIL)
        {
            start_time_us_ = timer_.nowUs();
            setState(State::Starting, "Start");
            setDuty(MOTOR_START_PERMIL);
        }
        else
        {
            setState(State::Running, "DirectStart");
            setDuty(target_duty_);
        }
        break;

    case State::Starting:
        // Перехід до заданого PWM після завершення запуску
        if (timer_.nowUs() - start_time_us_ >= MOTOR_START_US ||
            target_duty_ >= MOTOR_START_PERMIL)
        {
            setState(State::Running, "StartComplete");
            setDuty(target_duty_);
        }
        break;

    case State::Running:
        setDuty(target_duty_);
        break;
    }
}

void Motor::setDuty(uint16_t duty)
{
    int32_t difference = duty - duty_permille_;

    if (difference < 0)
        difference = -difference;

    if (difference < SPEED_CHANGE_PERMIL)
        return;

    duty_permille_ = duty;
    pwm_.setMotorDutyPermil(duty_permille_);
}

void Motor::stop()
{
    setState(State::Stopped, "Stop");
    duty_permille_ = 0;
    pwm_.setMotorDutyPermil(0U);
}

uint16_t Motor::dutyPermil() const
{
    return duty_permille_;
}

// Зміна стану та логування переходу FSM
void Motor::setState(State state, const char *event)
{
    if (state_ == state)
        return;

    State previous_state = state_;
    state_ = state;

    trace_.push("MOTOR",
                event,
                stateName(previous_state),
                stateName(state_));
}

// Отримання текстової назви стану FSM
const char *Motor::stateName(State state)
{
    switch (state)
    {
    case State::Stopped:
        return "Stopped";

    case State::Starting:
        return "Starting";

    case State::Running:
        return "Running";
    }

    return "Unknown";
}
