#pragma once
#include "cl/encoder.hpp"
#include "cl/servo.hpp"

class Mirror
{
public:
    Mirror(Encoder &encoder, Servo &servo);

    void toggle();        // Перемикання дозволу керування дзеркалом
    void onEncoderEdge(); // Обробка нових відліків енкодера
    bool enabled() const; // Поточний стан дозволу каналу

private:
    Encoder &encoder_;
    Servo &servo_;
    bool enabled_ = true;
};
