
#include "cl/encoder.hpp"
#include "config_app.hpp"

Encoder::Encoder(EncoderDrv &driver)
    : driver_(driver)
{
}

int32_t Encoder::onEdge()
{
    uint16_t current = driver_.readCount();
    int32_t delta = current - previous_count_;
    previous_count_ = current;

    // Корекція переповнення 16-бітного лічильника
    if (delta > 32767)
        delta -= 65536;
    else if (delta < -32768)
        delta += 65536;

    // Накопичення відліків енкодера
    accumulated_counts_ += delta;

    int32_t steps = accumulated_counts_ / ENCODER_COUNTS_PER_CLICK;
    accumulated_counts_ -= steps * ENCODER_COUNTS_PER_CLICK;

    return steps;
}
