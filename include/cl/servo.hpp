#pragma once
#include <cstdint>
#include "dl/pwm.hpp"

class Servo
{
public:
    explicit Servo(Pwm &pwm);

    void moveSteps(int32_t steps);
    int32_t angle() const;

private:
    Pwm &pwm_;
    int32_t angle_;
};
