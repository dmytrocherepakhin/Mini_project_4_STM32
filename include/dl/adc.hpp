#pragma once
#include "stm32f4xx_hal.h"
#include <cstdint>

class Adc
{
public:
    bool init(); // Ініціалізація ADC1, DMA та TIM2

    void handleDmaIrq(); // Обробка переривання DMA

    uint16_t lightRaw() const; // Результат вимірювання фоторезистора
    uint16_t potRaw() const;   // Результат вимірювання потенціометра

private:
    ADC_HandleTypeDef handle_adc_ = {};
    DMA_HandleTypeDef handle_dma_ = {};
    TIM_HandleTypeDef handle_adc_tim_ = {};

    uint32_t samples_[2] = {};
};
