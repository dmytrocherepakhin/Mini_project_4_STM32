#pragma once
#include <cstdint>
#include "dl/adc.hpp"

class Potentiometer
{
public:
    explicit Potentiometer(Adc &adc);

    void onSample();              // Обробка нового відліку ADC через IIR-фільтр
    uint16_t filteredRaw() const; // Отримання відфільтрованого значення

private:
    Adc &adc_;
    int32_t filtered_ = 0;
    bool initialized_ = false;
};
