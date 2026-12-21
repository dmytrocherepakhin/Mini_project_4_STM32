#pragma once
#include "dl/gpio.hpp"

class Led
{
public:
    explicit Led(Gpio &gpio);

    void set(bool enabled); // Увімкнення або вимкнення світлодіодів

private:
    Gpio &gpio_;
};
