#include "cl/led.hpp"

Led::Led(Gpio &gpio)
    : gpio_(gpio)
{
}

void Led::set(bool enabled)
{
    gpio_.setHeadlights(enabled);
}
