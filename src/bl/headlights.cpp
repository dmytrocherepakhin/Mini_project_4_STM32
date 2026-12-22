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

    if (enabled_)
        updateLight();
    else
        led_.set(false);
}

void Headlights::onSample()
{
    sensor_.onSample();

    if (enabled_)
        updateLight();
}

// Гістерезис автоматичного освітлення
void Headlights::updateLight()
{
    uint16_t raw = sensor_.filteredRaw();

    if (raw < DARKNESS_ON_BELOW)
        led_.set(true);
    else if (raw > DAYLIGHT_OFF_ABOVE)
        led_.set(false);
}

bool Headlights::enabled() const
{
    return enabled_;
}
