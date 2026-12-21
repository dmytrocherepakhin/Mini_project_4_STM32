#include "dl/gpio.hpp"
#include "config_board.hpp"

void Gpio::init()
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};

    // Головне світло
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);

    g.Pin = LED_PIN;
    g.Mode = GPIO_MODE_OUTPUT_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &g);

    // Кнопки керування каналами
    g.Pin = BUTTON1_LIGHT_PIN |
            BUTTON2_MOTOR_PIN |
            BUTTON3_ENCODER_PIN;

    g.Mode = GPIO_MODE_IT_RISING_FALLING;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BUTTON_PORT, &g);

    // Дозвіл переривань кнопок
    HAL_NVIC_SetPriority(EXTI3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);

    HAL_NVIC_SetPriority(EXTI4_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);

    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}

bool Gpio::buttonPressed(uint16_t pin)
{
    return HAL_GPIO_ReadPin(BUTTON_PORT, pin) == GPIO_PIN_RESET;
}

void Gpio::setHeadlights(bool enabled)
{
    HAL_GPIO_WritePin(
        LED_PORT,
        LED_PIN,
        enabled ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
