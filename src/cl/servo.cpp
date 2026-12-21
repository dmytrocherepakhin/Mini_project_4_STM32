
#include "cl/servo.hpp"
#include "config_app.hpp"

Servo::Servo(Pwm &pwm)
    : pwm_(pwm),
      angle_(SERVO_START_ANGLE)
{
}

void Servo::moveSteps(int32_t steps)
{
    if (steps == 0)
        return;

    // Обчислення нового кута
    int32_t new_angle = angle_ + steps * SERVO_DEG_PER_CLICK;

    // Обмеження кута повороту
    if (new_angle < 0)
        new_angle = 0;
    else if (new_angle > SERVO_MAX_ANGLE)
        new_angle = SERVO_MAX_ANGLE;

    if (new_angle == angle_)
        return;

    angle_ = new_angle;

    // Перетворення кута на тривалість PWM-імпульсу
    uint16_t pulse_us = SERVO_MIN_US + angle_ * (SERVO_MAX_US - SERVO_MIN_US) / SERVO_MAX_ANGLE;

    pwm_.setServoPulseUs(pulse_us);
}

int32_t Servo::angle() const
{
    return angle_;
}
