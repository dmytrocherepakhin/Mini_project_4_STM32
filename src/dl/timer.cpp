#include "dl/timer.hpp"
#include "config_board.hpp"

bool Timer::init()
{

    __HAL_RCC_TIM5_CLK_ENABLE(); // Дозвіл тактування TIM5

    // Налаштування лічильника
    handle_btn_tim_.Instance = TIMEBASE_TIMER;
    handle_btn_tim_.Init.Prescaler = TIM_CLOCK_HZ / TIMER_TICK_HZ - 1U;
    handle_btn_tim_.Init.CounterMode = TIM_COUNTERMODE_UP;
    handle_btn_tim_.Init.Period = 0xFFFFFFFFU;
    handle_btn_tim_.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    handle_btn_tim_.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    TIM_OC_InitTypeDef oc = {0}; // Налаштування каналів порівняння

    oc.OCMode = TIM_OCMODE_TIMING;
    oc.Pulse = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;

    if (HAL_TIM_OC_Init(&handle_btn_tim_) != HAL_OK ||
        HAL_TIM_OC_ConfigChannel(&handle_btn_tim_, &oc, TIM_CHANNEL_1) != HAL_OK ||
        HAL_TIM_OC_ConfigChannel(&handle_btn_tim_, &oc, TIM_CHANNEL_2) != HAL_OK ||
        HAL_TIM_OC_ConfigChannel(&handle_btn_tim_, &oc, TIM_CHANNEL_3) != HAL_OK)
    {
        return false;
    }

    // Спочатку всі переривання каналів вимкнені
    __HAL_TIM_DISABLE_IT(&handle_btn_tim_,
                         TIM_IT_CC1 | TIM_IT_CC2 | TIM_IT_CC3);

    __HAL_TIM_CLEAR_FLAG(&handle_btn_tim_,
                         TIM_FLAG_CC1 | TIM_FLAG_CC2 | TIM_FLAG_CC3);

    // Запуск лічильника
    if (HAL_TIM_Base_Start(&handle_btn_tim_) != HAL_OK)
    {
        return false;
    }

    // Дозвіл переривання TIM5 у NVIC
    HAL_NVIC_SetPriority(TIM5_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(TIM5_IRQn);
    return true;
}

void Timer::arm(uint32_t channel, uint32_t delayUs)
{
    uint32_t interrupt;
    uint32_t flag;

    switch (channel)
    {
    case TIM_CHANNEL_1:
        interrupt = TIM_IT_CC1;
        flag = TIM_FLAG_CC1;
        break;

    case TIM_CHANNEL_2:
        interrupt = TIM_IT_CC2;
        flag = TIM_FLAG_CC2;
        break;

    case TIM_CHANNEL_3:
        interrupt = TIM_IT_CC3;
        flag = TIM_FLAG_CC3;
        break;

    default:
        return;
    }

    if (delayUs == 0U)
        return;

    __HAL_TIM_DISABLE_IT(&handle_btn_tim_, interrupt);

    uint32_t deadline = __HAL_TIM_GET_COUNTER(&handle_btn_tim_) + delayUs;

    __HAL_TIM_SET_COMPARE(&handle_btn_tim_, channel, deadline);
    __HAL_TIM_CLEAR_FLAG(&handle_btn_tim_, flag);
    __HAL_TIM_ENABLE_IT(&handle_btn_tim_, interrupt);
}

void Timer::disarm(uint32_t channel)
{
    switch (channel)
    {
    case TIM_CHANNEL_1:
        __HAL_TIM_DISABLE_IT(&handle_btn_tim_, TIM_IT_CC1);
        __HAL_TIM_CLEAR_FLAG(&handle_btn_tim_, TIM_FLAG_CC1);
        break;

    case TIM_CHANNEL_2:
        __HAL_TIM_DISABLE_IT(&handle_btn_tim_, TIM_IT_CC2);
        __HAL_TIM_CLEAR_FLAG(&handle_btn_tim_, TIM_FLAG_CC2);
        break;

    case TIM_CHANNEL_3:
        __HAL_TIM_DISABLE_IT(&handle_btn_tim_, TIM_IT_CC3);
        __HAL_TIM_CLEAR_FLAG(&handle_btn_tim_, TIM_FLAG_CC3);
        break;
    }
}

void Timer::handleIrq()
{
    HAL_TIM_IRQHandler(&handle_btn_tim_);
}

uint32_t Timer::nowUs() const
{
    return __HAL_TIM_GET_COUNTER(&handle_btn_tim_);
}
