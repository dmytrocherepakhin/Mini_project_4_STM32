
#include "dl/encoder_drv.hpp"
#include "config_board.hpp"

bool EncoderDrv::init()
{
    // Дозвіл тактування периферії
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    // Налаштування входів енкодера
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = ENCODER_A_PIN | ENCODER_B_PIN;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = ENCODER_AF;

    HAL_GPIO_Init(ENCODER_PORT, &gpio);

    // Налаштування лічильника TIM3
    handle_encoder_tim_.Instance = ENCODER_TIMER;
    handle_encoder_tim_.Init.Prescaler = 0;
    handle_encoder_tim_.Init.CounterMode = TIM_COUNTERMODE_UP;
    handle_encoder_tim_.Init.Period = 0xFFFFU;
    handle_encoder_tim_.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    handle_encoder_tim_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    // Налаштування режиму енкодера
    TIM_Encoder_InitTypeDef enc = {0};
    enc.EncoderMode = TIM_ENCODERMODE_TI12;

    enc.IC1Polarity = TIM_ICPOLARITY_RISING;
    enc.IC1Selection = TIM_ICSELECTION_DIRECTTI;
    enc.IC1Prescaler = TIM_ICPSC_DIV1;
    enc.IC1Filter = 15;

    enc.IC2Polarity = TIM_ICPOLARITY_RISING;
    enc.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    enc.IC2Prescaler = TIM_ICPSC_DIV1;
    enc.IC2Filter = 15;

    if (HAL_TIM_Encoder_Init(&handle_encoder_tim_, &enc) != HAL_OK)
        return false;

    __HAL_TIM_SET_COUNTER(&handle_encoder_tim_, 0U);

    // Дозвіл переривання TIM3
    HAL_NVIC_SetPriority(TIM3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(TIM3_IRQn);

    // Запуск енкодера з перериваннями
    if (HAL_TIM_Encoder_Start_IT(&handle_encoder_tim_, TIM_CHANNEL_ALL) != HAL_OK)
        return false;

    return true;
}

uint16_t EncoderDrv::readCount() const
{
    return __HAL_TIM_GET_COUNTER(&handle_encoder_tim_);
}

void EncoderDrv::handleIrq()
{
    HAL_TIM_IRQHandler(&handle_encoder_tim_);
}
