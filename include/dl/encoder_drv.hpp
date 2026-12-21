
#pragma once
#include "stm32f4xx_hal.h"
#include <cstdint>

class EncoderDrv
{
public:
    bool init();                // Ініціалізація TIM3 у режимі енкодера
    uint16_t readCount() const; // Читання поточного значення лічильника
    void handleIrq();           // Обробка переривання TIM3

private:
    TIM_HandleTypeDef handle_encoder_tim_ = {};
};
