#pragma once
#include <cstdint>

class Gpio {
public:
    void init();
    bool buttonPressed(uint16_t pin);
    void setHeadlights(bool enabled);
};