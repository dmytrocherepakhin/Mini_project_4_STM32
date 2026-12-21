#include "bl/headlights.hpp"
#include "config_app.hpp"

Headlights::Headlights(LightSensor &sensor, Led &led)
    : sensor_(sensor),
      led_(led)
{
}

void Headlights::toggle()
{
    enabled_ = !enabled_;

    if (!enabled_)
    {
        light_on_ = false;
        led_.set(false);
    }
}

void Headlights::onSample()
{
    sensor_.onSample();

    if (!enabled_)
        return;

    uint16_t raw = sensor_.filteredRaw();

    // Гістерезис автоматичного освітлення
    if (!light_on_ && raw < DARKNESS_ON_BELOW)
    {
        light_on_ = true;
        led_.set(true);
    }
    else if (light_on_ && raw > DAYLIGHT_OFF_ABOVE)
    {
        light_on_ = false;
        led_.set(false);
    }
}

bool Headlights::enabled() const
{
    return enabled_;
}
