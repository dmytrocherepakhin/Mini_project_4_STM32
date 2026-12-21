#include "bl/engine.hpp"

Engine::Engine(Potentiometer &potentiometer, Motor &motor)
    : potentiometer_(potentiometer),
      motor_(motor)
{
}

void Engine::toggle()
{
    enabled_ = !enabled_;

    if (!enabled_)
    {
        motor_.stop();
    }
}

void Engine::onSample()
{
    potentiometer_.onSample();

    if (!enabled_)
        return;

    motor_.setSpeedFromRaw(potentiometer_.filteredRaw());
}

bool Engine::enabled() const
{
    return enabled_;
}
