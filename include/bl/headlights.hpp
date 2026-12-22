#pragma once
#include "cl/light_sensor.hpp"
#include "cl/led.hpp"

class Headlights
{
public:
    Headlights(LightSensor &sensor, Led &led);

    void toggle();
    void onSample();
    bool enabled() const;

private:
    LightSensor &sensor_;
    Led &led_;

    bool enabled_ = true;

    void updateLight();
};
