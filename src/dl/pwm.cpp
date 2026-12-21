
#include "dl/pwm.hpp"
#include "config_board.hpp"

bool Pwm::init()
{
    // Дозвіл тактування периферії
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM1_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();

    // Налаштування виходу сервоприводу
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = SERVO_PIN;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = SERVO_AF;
    HAL_GPIO_Init(SERVO_PORT, &gpio);

    // Налаштування виходу двигуна
    gpio.Pin = MOTOR_PIN;
    gpio.Alternate = MOTOR_AF;
    HAL_GPIO_Init(MOTOR_PORT, &gpio);

    // Налаштування TIM1 для сервоприводу
    handle_servo_tim_.Instance = SERVO_TIMER;
    handle_servo_tim_.Init.Prescaler =
        TIM_CLOCK_HZ / TIMER_TICK_HZ - 1U;
    handle_servo_tim_.Init.CounterMode = TIM_COUNTERMODE_UP;
    handle_servo_tim_.Init.Period =
        TIMER_TICK_HZ / SERVO_PWM_HZ - 1U;
    handle_servo_tim_.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    handle_servo_tim_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_PWM_Init(&handle_servo_tim_) != HAL_OK)
        return false;

    // Налаштування каналу PWM сервоприводу
    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = 1500U;
    oc.OCPolarity = SERVO_POLARITY;
    oc.OCFastMode = TIM_OCFAST_DISABLE;

    if (HAL_TIM_PWM_ConfigChannel(
            &handle_servo_tim_, &oc, SERVO_CHANNEL) != HAL_OK)
        return false;

    // Налаштування TIM4 для двигуна
    handle_motor_tim_.Instance = MOTOR_TIMER;
    handle_motor_tim_.Init.Prescaler =
        TIM_CLOCK_HZ / TIMER_TICK_HZ - 1U;
    handle_motor_tim_.Init.CounterMode = TIM_COUNTERMODE_UP;
    handle_motor_tim_.Init.Period =
        TIMER_TICK_HZ / MOTOR_PWM_HZ - 1U;
    handle_motor_tim_.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    handle_motor_tim_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_PWM_Init(&handle_motor_tim_) != HAL_OK)
        return false;

    // Налаштування каналу PWM двигуна
    oc.Pulse = 0U;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;

    if (HAL_TIM_PWM_ConfigChannel(
            &handle_motor_tim_, &oc, MOTOR_CHANNEL) != HAL_OK)
        return false;

    // Запуск PWM сервоприводу
    if (HAL_TIM_PWM_Start(&handle_servo_tim_, SERVO_CHANNEL) != HAL_OK)
        return false;

    // Запуск PWM двигуна
    if (HAL_TIM_PWM_Start(&handle_motor_tim_, MOTOR_CHANNEL) != HAL_OK)
    {
        HAL_TIM_PWM_Stop(&handle_servo_tim_, SERVO_CHANNEL);
        return false;
    }

    return true;
}

void Pwm::setServoPulseUs(uint16_t pulseUs)
{
    __HAL_TIM_SET_COMPARE(&handle_servo_tim_, SERVO_CHANNEL, pulseUs);
}

void Pwm::setMotorDutyPermil(uint16_t dutyPermil)
{
    if (dutyPermil > 1000U)
        dutyPermil = 1000U;

    uint32_t period = handle_motor_tim_.Init.Period + 1U;
    uint32_t pulse = period * dutyPermil / 1000U;

    __HAL_TIM_SET_COMPARE(&handle_motor_tim_, MOTOR_CHANNEL, pulse);
}
