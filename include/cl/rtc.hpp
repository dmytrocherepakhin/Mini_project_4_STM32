#pragma once

#include "dl/i2c.hpp"
#include <cstdint>

class Rtc
{
public:
    struct Time
    {
        uint8_t second;
        uint8_t minute;
        uint8_t hour;
        uint8_t day;
        uint8_t month;
        uint16_t year;
    };

    explicit Rtc(I2c& i2c);

    HAL_StatusTypeDef init();
    HAL_StatusTypeDef requestRead();
    HAL_StatusTypeDef onI2cComplete();

    Time time() const;
    bool valid() const;

private:
    enum class State : uint8_t
    {
        Idle,
        Reading,
        Writing
    };

    I2c& i2c_;

    State state_ = State::Idle;
    Time time_{};
    bool valid_ = false;

    uint8_t data_[7]{};

    static uint8_t toBCD(uint8_t value);
    static uint8_t fromBCD(uint8_t value);

    bool decode();
};
