#pragma once

#include "stm32f4xx_hal.h"
#include <cstdint>

class I2c
{
public:
    enum class State : uint8_t
    {
        Busy, // Транзакція триває
        Ok,   // Драйвер готовий або транзакція завершена
        Fail  // Помилка транзакції
    };

    bool init();

HAL_StatusTypeDef read(uint8_t address, uint16_t reg,
                       uint8_t* data, uint16_t size,
                       uint16_t reg_size = I2C_MEMADD_SIZE_8BIT);

HAL_StatusTypeDef write(uint8_t address, uint16_t reg,
                        uint8_t* data, uint16_t size,
                        uint16_t reg_size = I2C_MEMADD_SIZE_8BIT);

    State state() const;
    uint32_t lastError() const;

    // Обробники переривань
    void handleEventIrq();
    void handleErrorIrq();

    // Завершення транзакцій
    bool onComplete(I2C_HandleTypeDef *hi2c);
    bool onError(I2C_HandleTypeDef *hi2c);

private:
    I2C_HandleTypeDef handle_{};

    volatile State state_ = State::Fail;
    volatile uint32_t last_error_ = HAL_I2C_ERROR_NONE;
};
