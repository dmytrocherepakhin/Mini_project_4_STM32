#pragma once
#include "cl/light_sensor.hpp"
#include "cl/led.hpp"

class Headlights
{
public:
    Headlights(LightSensor &sensor, Led &led);

    void toggle();        // Перемикання дозволу автоматичного освітлення
    void onSample();      // Обробка нового значення освітленості
    bool enabled() const; // Поточний стан дозволу каналу

private:
    LightSensor &sensor_;
    Led &led_;
    bool enabled_ = true;
    bool light_on_ = false;
};
