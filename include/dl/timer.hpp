#pragma once
#include "stm32f4xx_hal.h"
#include <cstdint>

class Timer
{
public:
    bool init(); // Ініціалізація та запуск TIM5
    void arm(uint32_t channel, uint32_t delayUs); // Запланувати подію через delayUs мікросекунд
    void disarm(uint32_t channel); // Скасувати заплановану подію
    void handleIrq(); // Обробка апаратного переривання TIM5
    uint32_t nowUs() const; // Поточний час у мікросекундах

private:
    TIM_HandleTypeDef handle_btn_tim_ = {};
};
