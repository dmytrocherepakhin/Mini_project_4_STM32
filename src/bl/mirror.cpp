#include "bl/mirror.hpp"

Mirror::Mirror(Encoder &encoder, Servo &servo)
    : encoder_(encoder),
      servo_(servo)
{
}

void Mirror::toggle()
{
    enabled_ = !enabled_;
}

void Mirror::onEncoderEdge()
{
    int32_t steps = encoder_.onEdge();

    if (!enabled_ || steps == 0)
        return;

    servo_.moveSteps(-steps);
}

bool Mirror::enabled() const
{
    return enabled_;
}
