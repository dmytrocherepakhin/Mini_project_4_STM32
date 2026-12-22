#include "cl/rtc.hpp"
#include "config_board.hpp"
#include "config_app.hpp"
#include <cstring>

// Конструктор
Rtc::Rtc(I2c& i2c) : i2c_(i2c)
{
}

// Ініціалізація RTC
HAL_StatusTypeDef Rtc::init()
{
    if (!RTC_SET_TIME_FROM_BUILD)
        return requestRead();

    if (state_ != State::Idle)
        return HAL_BUSY;

    constexpr char date[] = __DATE__;
    constexpr char clock[] = __TIME__;
    constexpr char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";

    // Визначення номера місяця
    uint8_t month = 1;

    for (; month <= 12; ++month)
    {
        if (std::strncmp(date, months + (month - 1) * 3, 3) == 0)
            break;
    }

    if (month > 12)
        return HAL_ERROR;

    // Перетворення двох символів на число
    auto parse2 = [](const char* p) -> uint8_t
    {
        return (p[0] == ' ' ? 0 : p[0] - '0') * 10
               + (p[1] - '0');
    };

    data_[0] = toBCD(parse2(clock + 6)); // Секунди
    data_[1] = toBCD(parse2(clock + 3)); // Хвилини
    data_[2] = toBCD(parse2(clock));     // Години
    data_[3] = 1;                       // День тижня не використовуємо
    data_[4] = toBCD(parse2(date + 4));  // Число
    data_[5] = toBCD(month);             // Місяць
    data_[6] = toBCD(parse2(date + 9));  // Рік

    HAL_StatusTypeDef status =
        i2c_.write(RTC_I2C_ADDRESS, 0x00, data_, sizeof(data_));

    if (status == HAL_OK)
        state_ = State::Writing;

    return status;
}

// Запуск зчитування часу
HAL_StatusTypeDef Rtc::requestRead()
{
    if (state_ != State::Idle)
        return HAL_BUSY;

    HAL_StatusTypeDef status =
        i2c_.read(RTC_I2C_ADDRESS, 0x00, data_, sizeof(data_));

    if (status == HAL_OK)
        state_ = State::Reading;

    return status;
}

// Обробка завершення транзакції I2C
HAL_StatusTypeDef Rtc::onI2cComplete()
{
    if (state_ == State::Idle ||
        i2c_.state() == I2c::State::Busy)
        return HAL_BUSY;

    State completed = state_;
    state_ = State::Idle;

    if (i2c_.state() == I2c::State::Fail)
    {
        valid_ = false;
        return HAL_ERROR;
    }

    switch (completed)
    {
    case State::Reading:
        valid_ = decode();
        return valid_ ? HAL_OK : HAL_ERROR;

    case State::Writing:
        return requestRead();

    default:
        return HAL_ERROR;
    }
}

// Перетворення отриманих даних RTC
bool Rtc::decode()
{
    // Генератор зупинено або встановлений 12-годинний режим
    if ((data_[0] & 0x80U) || (data_[2] & 0x40U))
        return false;

    Time result{};

    result.second = fromBCD(data_[0]);
    result.minute = fromBCD(data_[1]);
    result.hour   = fromBCD(data_[2]);
    result.day    = fromBCD(data_[4]);
    result.month  = fromBCD(data_[5]);
    result.year   = 2000U + fromBCD(data_[6]);

    time_ = result;

    return true;
}

// Отримання останнього зчитаного часу
Rtc::Time Rtc::time() const
{
    return time_;
}

// Ознака наявності зчитаного часу
bool Rtc::valid() const
{
    return valid_;
}

// Перетворення у BCD
uint8_t Rtc::toBCD(uint8_t value)
{
    return ((value / 10U) << 4) | (value % 10U);
}

// Перетворення з BCD
uint8_t Rtc::fromBCD(uint8_t value)
{
    return (value >> 4) * 10U + (value & 0x0FU);
}
