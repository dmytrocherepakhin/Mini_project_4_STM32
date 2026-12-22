#include "dl/i2c.hpp"
#include "config_board.hpp"

// Ініціалізація I2C
bool I2c::init()
{
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();

    GPIO_InitTypeDef gpio{};

    gpio.Pin       = I2C_SCL_PIN | I2C_SDA_PIN;
    gpio.Mode      = GPIO_MODE_AF_OD;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = I2C_AF;

    HAL_GPIO_Init(I2C_PORT, &gpio);

    handle_.Instance            = I2C_INSTANCE;
    handle_.Init.ClockSpeed     = I2C_CLOCK_HZ;
    handle_.Init.DutyCycle      = I2C_DUTYCYCLE_2;
    handle_.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;

    if (HAL_I2C_Init(&handle_) != HAL_OK)
    {
        state_ = State::Fail;
        last_error_ = HAL_I2C_GetError(&handle_);
        return false;
    }

    state_ = State::Ok;

    HAL_NVIC_SetPriority(I2C_EV_IRQ, 6, 0);
    HAL_NVIC_EnableIRQ(I2C_EV_IRQ);

    HAL_NVIC_SetPriority(I2C_ER_IRQ, 6, 0);
    HAL_NVIC_EnableIRQ(I2C_ER_IRQ);

    return true;
}

// Запуск неблокувального зчитування
HAL_StatusTypeDef I2c::read(uint8_t address, uint16_t reg,
                            uint8_t* data, uint16_t size,
                            uint16_t reg_size)
{
    if (handle_.Instance == nullptr || !data || size == 0)
        return HAL_ERROR;

    if (state_ == State::Busy ||
        __HAL_I2C_GET_FLAG(&handle_, I2C_FLAG_BUSY))
        return HAL_BUSY;

    state_ = State::Busy;
    last_error_ = HAL_I2C_ERROR_NONE;

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read_IT(
        &handle_, address << 1,
        reg, reg_size, data, size);

    if (status != HAL_OK)
    {
        last_error_ = HAL_I2C_GetError(&handle_);
        state_ = State::Fail;
    }

    return status;
}

// Запуск неблокувального запису
HAL_StatusTypeDef I2c::write(uint8_t address, uint16_t reg,
                             uint8_t* data, uint16_t size,
                             uint16_t reg_size)
{
    if (handle_.Instance == nullptr || !data || size == 0)
        return HAL_ERROR;

    if (state_ == State::Busy ||
        __HAL_I2C_GET_FLAG(&handle_, I2C_FLAG_BUSY))
        return HAL_BUSY;

    state_ = State::Busy;
    last_error_ = HAL_I2C_ERROR_NONE;

    HAL_StatusTypeDef status = HAL_I2C_Mem_Write_IT(
        &handle_, address << 1,
        reg, reg_size, data, size);

    if (status != HAL_OK)
    {
        last_error_ = HAL_I2C_GetError(&handle_);
        state_ = State::Fail;
    }

    return status;
}

// Отримання поточного стану
I2c::State I2c::state() const
{
    return state_;
}

// Отримання коду останньої помилки
uint32_t I2c::lastError() const
{
    return last_error_;
}

// Переривання подій I2C
void I2c::handleEventIrq()
{
    HAL_I2C_EV_IRQHandler(&handle_);
}

// Переривання помилок I2C
void I2c::handleErrorIrq()
{
    HAL_I2C_ER_IRQHandler(&handle_);
}

// Успішне завершення транзакції
bool I2c::onComplete(I2C_HandleTypeDef* hi2c)
{
    if (hi2c != &handle_ || state_ != State::Busy)
        return false;

    state_ = State::Ok;

    return true;
}

// Помилка транзакції
bool I2c::onError(I2C_HandleTypeDef* hi2c)
{
    if (hi2c != &handle_ || state_ != State::Busy)
        return false;

    last_error_ = HAL_I2C_GetError(&handle_);
    state_ = State::Fail;

    return true;
}
