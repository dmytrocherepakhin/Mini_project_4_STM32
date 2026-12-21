#pragma once
#include <cstdint>
#include "dl/encoder_drv.hpp"

class Encoder
{
public:
    explicit Encoder(EncoderDrv &driver);

    int32_t onEdge(); // Обробка зміни лічильника TIM3, повертає кількість завершених кроків енкодера зі знаком напрямку

private:
    EncoderDrv &driver_;
    uint16_t previous_count_ = 0;
    int32_t accumulated_counts_ = 0;
};
