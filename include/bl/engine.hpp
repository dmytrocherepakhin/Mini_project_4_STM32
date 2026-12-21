#pragma once
#include "cl/potentiometer.hpp"
#include "cl/motor.hpp"

class Engine
{
public:
    Engine(Potentiometer &potentiometer, Motor &motor);

    void toggle();        // Перемикання дозволу роботи двигуна
    void onSample();      // Обробка нового значення потенціометра
    bool enabled() const; // Поточний стан дозволу каналу

private:
    Potentiometer &potentiometer_;
    Motor &motor_;
    bool enabled_ = true;
};
