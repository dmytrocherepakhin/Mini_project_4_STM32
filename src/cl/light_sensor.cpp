#include "cl/light_sensor.hpp"
#include "config_app.hpp"

LightSensor::LightSensor(Adc &adc)
    : adc_(adc)
{
}

void LightSensor::onSample()
{
    int32_t raw = adc_.lightRaw();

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

uint16_t LightSensor::filteredRaw() const
{
    return filtered_;
}
