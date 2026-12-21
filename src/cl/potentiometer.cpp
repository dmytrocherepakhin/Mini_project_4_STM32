#include "cl/potentiometer.hpp"
#include "config_app.hpp"

Potentiometer::Potentiometer(Adc &adc)
    : adc_(adc)
{
}

void Potentiometer::onSample()
{
    int32_t raw = adc_.potRaw();

    // Ініціалізація фільтра першим відліком
    if (!initialized_)
    {
        filtered_ = raw;
        initialized_ = true;
        return;
    }

    // IIR-фільтрація аналогового сигналу
    filtered_ += (raw - filtered_) / ANALOG_FILTER_DIVISOR;
}

uint16_t Potentiometer::filteredRaw() const
{
    return filtered_;
}
